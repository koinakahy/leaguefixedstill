#pragma once
#include "AutoplayMode.h"
#include <cmath>

namespace autoplay {
struct HumanTiming {double decision,move,approach,adjust,settle;};
inline HumanTiming humanTiming(Mode mode,uint64_t key,double remaining) {
    if(baseMode(mode)!=Mode::Natural) return {0,0,0,0,0.025};
    const auto variation=[key](unsigned shift) {return ((key>>shift)&255)/255.0;};
    HumanTiming t{1.1+variation(0)*.65,1.0+variation(8)*.4,
                  1.6+variation(16)*.45,.3+variation(24)*.2,.45+variation(32)*.2};
    const double total=t.decision+t.move+t.approach+t.adjust+t.settle;
    // Spend only part of a KNOWN remaining turn on presentation. Preserve a
    // reserve for frame delays, native revalidation and submission. Unknown
    // clocks get a compact sequence, never a guessed full turn duration.
    const double scale=remaining<0 || !std::isfinite(remaining)?0.25:
        std::clamp((remaining-0.65)*0.6/total,0.025,1.0);
    return {t.decision*scale,t.move*scale,t.approach*scale,t.adjust*scale,t.settle*scale};
}
inline double smoothProgress(double elapsed,double duration) {
    const double t=duration>0?std::clamp(elapsed/duration,0.0,1.0):1.0;
    return t*t*(3-2*t);
}
inline double moveProgress(double elapsed,double duration) {
    const double t=duration>0?std::clamp(elapsed/duration,0.0,1.0):1.0;
    // Briefly inspect the intermediate placement before correcting it. This
    // pause is inside the existing movement budget, not extra timer usage.
    if(t<.44) return .5*t/.44;
    if(t<.57) return .5;
    return .5+.5*(t-.57)/.43;
}
inline double powerAt(double target,double elapsed,HumanTiming timing) {
    const double t=timing.approach>0?std::clamp(elapsed/timing.approach,0.0,1.0):1.0;
    // Pull back, hold to judge the aim, then finish the drag. The released
    // power remains exactly the native-verified candidate's power.
    if(t<.4) return target*(.2+.62*smoothProgress(t,.4));
    if(t<.78) return target*.82;
    return target*(.82+.18*smoothProgress(t-.78,.22));
}
inline double aimAt(double initial,double target,double elapsed,HumanTiming timing,uint64_t key) {
    constexpr double pi=3.14159265358979323846;
    const double diff=std::remainder(target-initial,2*pi);
    const double offset=(key&1?1.0:-1.0)*(.009+((key>>40)&255)/255.0*.015);
    if(timing.approach>0 && elapsed<timing.approach) {
        const double t=std::clamp(elapsed/timing.approach,0.0,1.0),smooth=t*t*(3-2*t);
        return std::remainder(initial+(diff+offset)*smooth,2*pi);
    }
    if(timing.adjust>0 && elapsed<timing.approach+timing.adjust) {
        const double t=smoothProgress(elapsed-timing.approach,timing.adjust);
        return std::remainder(target+offset*(1-t),2*pi);
    }
    return target;
}
inline bool hasTimeToSubmit(double remaining) {return remaining<0 || remaining>0.15;}
}
