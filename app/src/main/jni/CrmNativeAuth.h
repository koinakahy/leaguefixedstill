#pragma once
#if defined(CRM_AUTH_HOST_TEST) && defined(__ANDROID__)
#error "Host-only auth test injection must never be compiled into Android"
#endif
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

namespace crm_auth {
// Protocol v3 capability bit positions; keep in sync with the CRM server.
enum class Feature { Settings=0, Overlay=1, Aim=2, Autoplay=3, GoldenShot=4, Queue=5, NoAds=6 };
struct Info { std::string expiry, status, credit, name; };

// No JNI setter accepts a TTL, success flag, decrypted payload or session.
// Java gets only encrypted request bytes and returns untrusted response bytes.
class Authority {
    struct State;
    std::unique_ptr<State> state_;
public:
    struct Revision { uint64_t generation, sequence; };
    class Attempt {
        friend class Authority;
        struct Data;
        std::unique_ptr<Data> data_;
        Attempt();
    public:
        ~Attempt();
        Attempt(const Attempt&) = delete;
        Attempt& operator=(const Attempt&) = delete;
        const std::string& wire() const;
    };
    // Holds the session lock through the operation: logout/renewal cannot race
    // between the authorization check and the immediate native delegate call.
    class Permit {
        friend class Authority;
        State* state_;
        std::unique_lock<std::recursive_mutex> lock_;
        uint64_t generation_;
        uint32_t capability_;
        Permit(State&, Feature, uint64_t);
    public:
        Permit(Permit&&) = default;
        explicit operator bool() const;
        uint64_t generation() const { return generation_; }
    };
    Authority();
    ~Authority();
    Authority(const Authority&) = delete;
    Authority& operator=(const Authority&) = delete;
#ifdef CRM_AUTH_HOST_TEST
    // Test-only public pins and clock; never enabled by Android.mk.
    Authority(const char* signing, const char* wrapping, int64_t (*clock)());
#endif
    std::unique_ptr<Attempt> begin(const std::string& license, const std::string& device,
                                   bool renewal, std::string& error, uint64_t expectedGeneration = 0);
    std::unique_ptr<Attempt> renew(const std::string& device, std::string& error, uint64_t expectedGeneration = 0);
    bool finish(Attempt&, const std::string& response, std::string& error);
    void fail(Attempt&);
    void revoke();
    void invalidateIfUnchanged(Revision);
    Revision revision();
    void maintenance(bool enabled);
    bool valid();
    uint64_t generation();
    Info info();
    Permit require(Feature, uint64_t expectedGeneration = 0);
};
Authority& session();
} // namespace crm_auth
