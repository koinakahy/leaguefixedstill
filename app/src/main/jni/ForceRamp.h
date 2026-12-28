#pragma once
#include "AutoplayMode.h"
#include <cmath>

namespace autoplay {
// A per-board search preference, never a mutation of the user's saved force.
class ForceRamp {
    int percent_=100;
    double phaseAt_=0;
    unsigned probes_=0;
public:
    static bool urgent(double remaining) {
        return std::isfinite(remaining) && remaining>=0 && remaining<=4.0;
    }
    void begin(ScanOptions options,double now) {
        percent_=options.cleanTable?100:std::clamp(options.forcePercent,5,100);
        phaseAt_=now;probes_=0;
    }
    int percent() const {return percent_;}
    void completedProbe() {++probes_;}
    bool advance(double now,double remaining,bool exhausted) {
        if(percent_==100 || !std::isfinite(now) || remaining==0) return false;
        // Unknown native clocks do not invent a turn deadline, but still
        // escalate quickly instead of starving stronger candidates forever.
        double budget=.20;
        if(std::isfinite(remaining) && remaining>4.0) {
            const int levels=(100-percent_+9)/10;
            budget=std::clamp((remaining-4.0)/(levels+1),.025,.20);
        }
        if(!urgent(remaining) && !exhausted && probes_<24 && now-phaseAt_<budget) return false;
        percent_=urgent(remaining)?100:std::min(100,percent_+10);
        phaseAt_=now;probes_=0;
        return true;
    }
};
} // namespace autoplay
