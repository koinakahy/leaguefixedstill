#pragma once
#include "offsets.h"
#include <cmath>
#include <cstdint>
#include <cstring>

namespace native_disc {
// Constructor 0x190DB1C stores the radius at +32. TableLogic +440/+448
// are passed to DiscPhysics +152 and are NOT radii.
inline double radius(uintptr_t disc) {
    if (disc < 0x10000 || (disc & 7)) return 0;
    double value = 0;
    std::memcpy(&value,reinterpret_cast<const void*>(disc + offsets::DiscPhysicsRadius),sizeof(value));
    return std::isfinite(value) && value > 0 && value < 10 ? value : 0;
}
} // namespace native_disc
