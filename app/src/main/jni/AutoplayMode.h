#pragma once
#include <atomic>
#include <cstdint>
#include <algorithm>

namespace autoplay {
enum class Mode : int { Off = 0, Fast = 1, Natural = 2, Sweep360 = 3 };
inline Mode modeFromSelection(int selection) {
    return selection >= 0 && selection <= 3 ? static_cast<Mode>(selection) : Mode::Off;
}
inline Mode baseMode(Mode mode) {
    const int value=static_cast<int>(mode);
    return modeFromSelection(value);
}
inline int cleanProfile(int selection) {
    return selection>=0 && selection<=2?selection:0;
}
inline int effectiveClean(Mode mode,int selection) {
    return baseMode(mode)==Mode::Natural?0:cleanProfile(selection);
}
struct ScanOptions {
    int depth=4, forcePercent=60;
    int cleanTable=0; // 0 Off, 1 Own Pucks, 2 Aggressive (leave one opponent).
    bool cushionOnly=false;
    bool aggressive() const {return cleanTable==2;}
    int maxStage() const {
        const int minimumDepth=aggressive()?5:cleanTable?4:1;
        return std::clamp(std::max(depth,minimumDepth),1,5)-1;
    }
    double preferredPower() const {return cleanTable?1.0:std::clamp(forcePercent,5,100)/100.0;}
};
struct Pacing { double decisionPause, aimHold; };
inline Pacing pacing(Mode mode, uint64_t boardKey) {
    if (baseMode(mode) != Mode::Natural) return {0.0,0.025};
    // Presentation cadence only; both modes search at the same speed.
    return {0.45 + (boardKey % 301) / 1000.0,
            0.28 + ((boardKey >> 12) % 221) / 1000.0};
}
} // namespace autoplay
