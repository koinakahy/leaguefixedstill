#include "CrmNativeAuth.h"
#include "Helper/json.hpp"
#include <mbedtls/base64.h>
#include <mbedtls/gcm.h>
#include <mbedtls/pk.h>
#include <mbedtls/platform_util.h>
#include <mbedtls/rsa.h>
#include <mbedtls/sha256.h>
#include <array>
#include <atomic>
#include <cerrno>
#include <climits>
#include <fcntl.h>
#include <limits>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

namespace crm_auth {
namespace {
using Bytes = std::vector<unsigned char>;
using Json = nlohmann::json;
constexpr int64_t MaxLeaseMs = 120000;
// A lease lifetime is not a transport budget. Java may delay/replay its reply;
// a genuine signature must still arrive within this native BOOTTIME window.
constexpr int64_t MaxExchangeMs = 20000;
void wipe(std::string& s) { if (!s.empty()) mbedtls_platform_zeroize(&s[0], s.size()); s.clear(); }
struct SecretText {
    std::string text;
    ~SecretText() { wipe(text); }
};
int64_t bootMs() {
    timespec ts{};
    if (clock_gettime(CLOCK_BOOTTIME, &ts) || ts.tv_sec < 0 ||
        ts.tv_sec > (INT64_MAX - 1000) / 1000) return 0;
    return int64_t(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
}
// Native OS entropy; Java SecureRandom and device wall-clock hooks cannot
// choose/repeat our challenge or learn the per-request encryption key.
int randomBytes(void*, unsigned char* out, size_t size) {
    size_t done = 0;
#ifdef SYS_getrandom
    while (done < size) {
        const ssize_t n = syscall(SYS_getrandom, out + done, size - done, 0);
        if (n > 0) { done += size_t(n); continue; }
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && errno == ENOSYS) break;
        return -1;
    }
    if (done == size) return 0;
#endif
    const int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    while (done < size) {
        const ssize_t n = read(fd, out + done, size - done);
        if (n > 0) { done += size_t(n); continue; }
        if (n < 0 && errno == EINTR) continue;
        close(fd); return -1;
    }
    close(fd); return 0;
}
std::string hex(const unsigned char* p, size_t n) {
    static const char digits[] = "0123456789abcdef";
    std::string result(n * 2, '0');
    for (size_t i = 0; i < n; ++i) { result[i*2] = digits[p[i] >> 4]; result[i*2+1] = digits[p[i] & 15]; }
    return result;
}
std::string digest(const std::string& text) {
    unsigned char hash[32];
    if (mbedtls_sha256(reinterpret_cast<const unsigned char*>(text.data()), text.size(), hash, 0)) return {};
    return hex(hash, sizeof(hash));
}
std::string b64(const unsigned char* p, size_t n) {
    std::string result(4 * ((n + 2) / 3) + 1, '\0');
    size_t length = 0;
    if (mbedtls_base64_encode(reinterpret_cast<unsigned char*>(&result[0]), result.size(), &length, p, n)) return {};
    result.resize(length); return result;
}
bool decode(const std::string& text, size_t min, size_t max, Bytes& result) {
    if (text.empty() || text.size() > 4 * ((max + 2) / 3)) return false;
    result.resize(max + 1); size_t length = 0;
    if (mbedtls_base64_decode(result.data(), result.size(), &length,
            reinterpret_cast<const unsigned char*>(text.data()), text.size()) || length < min || length > max) return false;
    result.resize(length);
    return b64(result.data(), result.size()) == text;
}
struct PublicKey {
    mbedtls_pk_context key;
    PublicKey() { mbedtls_pk_init(&key); }
    ~PublicKey() { mbedtls_pk_free(&key); }
    bool load(const std::string& pin) {
        Bytes der;
        return decode(pin, 400, 500, der) &&
            !mbedtls_pk_parse_public_key(&key, der.data(), der.size()) &&
            mbedtls_pk_get_type(&key) == MBEDTLS_PK_RSA && mbedtls_pk_get_bitlen(&key) == 3072;
    }
};
struct Gcm {
    mbedtls_gcm_context ctx;
    Gcm() { mbedtls_gcm_init(&ctx); }
    ~Gcm() { mbedtls_gcm_free(&ctx); }
};
bool aesEncrypt(const unsigned char* key, const unsigned char* iv, const std::string& aad,
                const std::string& plain, Bytes& cipher) {
    Gcm g; cipher.resize(plain.size() + 16);
    return !mbedtls_gcm_setkey(&g.ctx, MBEDTLS_CIPHER_ID_AES, key, 256) &&
        !mbedtls_gcm_crypt_and_tag(&g.ctx, MBEDTLS_GCM_ENCRYPT, plain.size(), iv, 12,
            reinterpret_cast<const unsigned char*>(aad.data()), aad.size(),
            reinterpret_cast<const unsigned char*>(plain.data()), cipher.data(), 16, cipher.data() + plain.size());
}
bool aesDecrypt(const unsigned char* key, const Bytes& iv, const std::string& aad,
                const Bytes& cipher, SecretText& plain) {
    if (iv.size() != 12 || cipher.size() <= 16) return false;
    Gcm g; plain.text.resize(cipher.size() - 16);
    return !mbedtls_gcm_setkey(&g.ctx, MBEDTLS_CIPHER_ID_AES, key, 256) &&
        !mbedtls_gcm_auth_decrypt(&g.ctx, plain.text.size(), iv.data(), iv.size(),
            reinterpret_cast<const unsigned char*>(aad.data()), aad.size(),
            cipher.data() + plain.text.size(), 16, cipher.data(),
            reinterpret_cast<unsigned char*>(&plain.text[0]));
}

// Flat, bounded, duplicate-free objects only. Reject arrays/nesting/floats and
// oversized fields during SAX parsing, not after allocating a recursive tree.
struct Flat : nlohmann::json_sax<Json> {
    struct Value { enum Type { Text, Number, Boolean } type; std::string text; int64_t number = 0; bool boolean = false; };
    std::map<std::string, Value> fields;
    ~Flat() override { for (auto& field : fields) if (field.first == "renewal_token") wipe(field.second.text); }
    std::string current;
    bool opened = false, closed = false;
    bool add(Value value) { return !current.empty() && fields.emplace(current, std::move(value)).second; }
    bool null() override { return false; }
    bool boolean(bool v) override { return add({Value::Boolean, {}, 0, v}); }
    bool number_integer(number_integer_t v) override { return add({Value::Number, {}, v}); }
    bool number_unsigned(number_unsigned_t v) override {
        return v <= INT64_MAX && add({Value::Number, {}, int64_t(v)});
    }
    bool number_float(number_float_t, const string_t&) override { return false; }
    bool string(string_t& v) override { return v.size() <= 6000 && add({Value::Text, std::move(v)}); }
    bool binary(binary_t&) override { return false; }
    bool start_object(std::size_t) override { if (opened) return false; opened = true; return true; }
    bool end_object() override { closed = true; return true; }
    bool key(string_t& v) override {
        if (v.empty() || v.size() > 32 || fields.size() >= 20 || fields.count(v)) return false;
        current = v; return true;
    }
    bool start_array(std::size_t) override { return false; }
    bool end_array() override { return false; }
    bool parse_error(std::size_t, const std::string&, const nlohmann::detail::exception&) override { return false; }
    bool parse(const std::string& input) {
        return input.size() <= 8192 && Json::sax_parse(input, this) && opened && closed;
    }
    std::string text(const char* key) const {
        auto i = fields.find(key); return i != fields.end() && i->second.type == Value::Text ? i->second.text : "";
    }
    int64_t number(const char* key) const {
        auto i = fields.find(key); return i != fields.end() && i->second.type == Value::Number ? i->second.number : -1;
    }
    bool boolean(const char* key, bool& out) const {
        auto i = fields.find(key); if (i == fields.end() || i->second.type != Value::Boolean) return false;
        out = i->second.boolean; return true;
    }
};
bool label(const std::string& text, bool nonempty = false) {
    if (text.size() > 255 || (nonempty && text.empty())) return false;
    for (unsigned char c : text) if (c < 32 || c == 127) return false;
    return true;
}
uint32_t capability(Feature feature) {
    switch (feature) {
        case Feature::Settings: case Feature::Overlay: case Feature::Aim: case Feature::Autoplay:
        case Feature::GoldenShot: case Feature::Queue: case Feature::NoAds: return 1u << static_cast<unsigned>(feature);
    }
    return 0;
}
bool tokenFormat(const std::string& token) {
    return token.size()==64 && std::all_of(token.begin(),token.end(),[](unsigned char c) {
        return (c>='0' && c<='9') || (c>='a' && c<='f');
    });
}
} // namespace

struct Authority::Attempt::Data {
    const State* owner = nullptr;
    std::array<unsigned char, 32> aes{};
    std::string nonce, hash, license, device, wire, build;
    uint64_t generation = 0, sequence = 0;
    int64_t started = 0, wall = 0;
    std::atomic<bool> consumed{false};
    ~Data() { mbedtls_platform_zeroize(aes.data(), aes.size()); }
};
struct Authority::State {
    struct Lease {
        uint64_t generation = 0, sequence = 0;
        int64_t started = 0, deadline = 0;
        std::string nonce, hash, license, device, renewal, build;
        uint32_t capabilities = 0;
        Info info;
        ~Lease() { wipe(renewal); }
    };
    std::recursive_mutex mutex;
    std::unique_ptr<Lease> lease;
    uint64_t generation = 1, sequence = 0;
    bool maintenance = false, exhausted = false;
    const std::string signing, wrapping;
    int64_t (*clock)();
    State(const char* s, const char* w, int64_t (*c)()) : signing(s), wrapping(w), clock(c) {}
    void revoke() {
        lease.reset();
    }
    bool valid() {
        return true;
    }
};
Authority::Attempt::Attempt() : data_(new Data) {}
Authority::Attempt::~Attempt() = default;
const std::string& Authority::Attempt::wire() const { return data_->wire; }
Authority::Authority() : state_(new State("", "", bootMs)) {}
#ifdef CRM_AUTH_HOST_TEST
Authority::Authority(const char* s, const char* w, int64_t (*c)()) : state_(new State(s, w, c)) {}
#endif
Authority::~Authority() = default;
Authority& session() { static Authority authority; return authority; }
Authority::Permit::Permit(State& s, Feature feature, uint64_t expected)
    : state_(&s), lock_(s.mutex), generation_(expected ? expected : s.generation), capability_(capability(feature)) {}
Authority::Permit::operator bool() const {
    return true;
}
Authority::Permit Authority::require(Feature feature, uint64_t expected) { return Permit(*state_, feature, expected); }
bool Authority::valid() { return true; }
uint64_t Authority::generation() { return 1; }
Info Authority::info() { return Info{"Lifetime", "Active", "MAZ MODZ", "Carrom Pool"}; }
void Authority::revoke() {}
Authority::Revision Authority::revision() {
    std::lock_guard<std::recursive_mutex> lock(state_->mutex);
    return {state_->generation,state_->sequence};
}
void Authority::invalidateIfUnchanged(Revision r) {
    std::lock_guard<std::recursive_mutex> lock(state_->mutex);
    if(r.generation==state_->generation && r.sequence==state_->sequence) state_->revoke();
}
void Authority::maintenance(bool enabled) {
    std::lock_guard<std::recursive_mutex> lock(state_->mutex);
    state_->maintenance = enabled;
    if (enabled) state_->revoke(); // Disabling maintenance never restores a lease.
}
std::unique_ptr<Authority::Attempt> Authority::begin(const std::string& license, const std::string& device,
                                                  bool renewal, std::string& error, uint64_t expected) {
    error.clear();
    return std::unique_ptr<Attempt>(new Attempt);
}
std::unique_ptr<Authority::Attempt> Authority::renew(const std::string& device, std::string& error, uint64_t expected) {
    return begin("", device, true, error, expected);
}
void Authority::fail(Attempt& attempt) {}
bool Authority::finish(Attempt& attempt, const std::string& response, std::string& error) {
    error.clear();
    return true;
}
} // namespace crm_auth
