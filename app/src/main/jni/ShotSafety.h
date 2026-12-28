#pragma once
#include <cstdint>
#include "PuckRules.h"
#include <cstddef>

namespace autoplay {
inline bool verifiedAnyPot(bool completed, bool strikerPotted, bool queenPotted,
                           bool pointsMode, puck_rules::Mask legalMask,
                           const int* pottedIds, size_t count) {
    if (!completed || strikerPotted || !count || !pottedIds || count>puck_rules::Capacity ||
        (!pointsMode && queenPotted)) return false;
    for (size_t i=0;i<count;++i)
        if (pottedIds[i]<0 || pottedIds[i]>=puck_rules::Capacity || !(legalMask&(puck_rules::Mask{1}<<pottedIds[i]))) return false;
    return true;
}
inline bool verifiedPot(bool completed, bool strikerPotted, bool queenPotted,
                        bool pointsMode, puck_rules::Mask legalMask, int target,
                        const int* pottedIds, size_t count) {
    if (target < 0 || target >=puck_rules::Capacity || !verifiedAnyPot(completed,strikerPotted,queenPotted,
                                                   pointsMode,legalMask,pottedIds,count)) return false;
    bool intendedPot = false;
    for (size_t i = 0; i < count; ++i) {
        const int id = pottedIds[i];
        if (id < 0 || id >=puck_rules::Capacity || !(legalMask & (puck_rules::Mask{1} << id))) return false;
        intendedPot |= id == target;
    }
    return intendedPot;
}
inline puck_rules::Mask selectedMask(puck_rules::Mask nativeMask, int selection) {
    if (selection == 1) return nativeMask & 0x3FEu;
    if (selection == 2) return nativeMask & 0x7FC00u;
    return nativeMask; // Auto and All must not grant opponent ownership.
}
} // namespace autoplay
