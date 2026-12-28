#pragma once
#include "offsets.h"

#include <cstdint>

// Module 1477 only. All constructors, callback assignment and destruction are
// executed by the game, so C++ container/std::function ABIs never cross modules.
namespace native_table {
using Unary = void (*)(uintptr_t);
using Copy = void (*)(uintptr_t, uintptr_t);
using Effects = void (*)(uintptr_t, char);
struct Api {
    Unary construct;
    Copy copyConstruct;
    Copy assignCallbacks;
    Unary destroy;
    Effects effects;
};

class IsolatedCopy {
    alignas(16) uint8_t empty_[offsets::TableLogicObjectSize]{};
    alignas(16) uint8_t copy_[offsets::TableLogicObjectSize]{};
    Api api_;
    bool ready_ = false;
public:
    IsolatedCopy(uintptr_t source, Api api) : api_(api) {
        if (!source || !api.construct || !api.copyConstruct ||
            !api.assignCallbacks || !api.destroy || !api.effects) return;
        api_.construct(reinterpret_cast<uintptr_t>(empty_));
        api_.copyConstruct(reinterpret_cast<uintptr_t>(copy_), source);
        // Same default delegates as the game's own bot simulation (0x183C9E4).
        api_.assignCallbacks(reinterpret_cast<uintptr_t>(copy_) + offsets::TableLogicCallbacks,
                             reinterpret_cast<uintptr_t>(empty_) + offsets::TableLogicCallbacks);
        api_.effects(reinterpret_cast<uintptr_t>(copy_), 0);
        ready_ = true;
    }
    ~IsolatedCopy() {
        if (ready_) {
            api_.destroy(reinterpret_cast<uintptr_t>(copy_));
            api_.destroy(reinterpret_cast<uintptr_t>(empty_));
        }
    }
    IsolatedCopy(const IsolatedCopy&) = delete;
    IsolatedCopy& operator=(const IsolatedCopy&) = delete;
    uintptr_t get() { return ready_ ? reinterpret_cast<uintptr_t>(copy_) : 0; }
};
} // namespace native_table
