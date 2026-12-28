#pragma once
#include <cstddef>
#include <cstdint>
#include <dlfcn.h>

#include <jni.h>

// Release runtime ABI. Selected feature values come from the compiled provider.
namespace runtime_profile {
struct Api {
    uint32_t version;
    bool (*bind)(uintptr_t);
    uint64_t (*lock)(uint64_t);
    void (*unlock)();
    uintptr_t (*get)(uint32_t);
    uint64_t (*generation)();
    void (*init)(JavaVM*);
};
inline const Api* api() {
    static const Api* value = []() -> const Api* {
        void* handle = dlopen("libHwRuntime.so", RTLD_NOW | RTLD_LOCAL);
        if (!handle) return nullptr;
        auto entry = reinterpret_cast<const Api*(*)()>(dlsym(handle, "hw_runtime_api_v1"));
        const Api* found = entry ? entry() : nullptr;
        return found && found->version == 1 ? found : nullptr;
    }();
    return value;
}
class Guard {
    const Api* api_;
    uint64_t generation_;
public:
    explicit Guard(uint64_t expected = 0) : api_(api()), generation_(api_ ? api_->lock(expected) : 0) {}
    ~Guard() { if (generation_) api_->unlock(); }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
    explicit operator bool() const { return generation_ != 0; }
    uint64_t generation() const { return generation_; }
};
inline uintptr_t get(uint32_t id) { const auto* a=api(); return a ? a->get(id) : 0; }
inline uint64_t generation() { const auto* a=api(); return a ? a->generation() : 1; }
inline bool ready() { Guard guard; return bool(guard); }
inline bool bind(uintptr_t base) { const auto* a=api(); return a && a->bind(base); }
inline void init(JavaVM* vm) { const auto* a=api(); if (a && a->init) a->init(vm); }
}
