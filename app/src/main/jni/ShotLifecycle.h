#pragma once
#include <cstdint>

// A submission is not success. Rearm only after the game acknowledges the
// request (controls disabled / physics started) and later enables local input.
// A timeout without that acknowledgement never retries automatically.
namespace autoplay {
struct ShotLifecycle {
    bool pending = false;
    bool acknowledged = false;
    bool timedOut = false;
    double submittedAt = 0;
    void submitted(double now) {
        pending = true;
        acknowledged = false;
        timedOut = false;
        submittedAt = now;
    }
    void observe(bool localEnabled, bool animating, double now) {
        if (!pending) return;
        if (!localEnabled || animating) acknowledged = true;
        if (acknowledged && localEnabled && !animating) {
            pending = false;
            timedOut = false;
        } else if (!acknowledged && now - submittedAt > 3.0) {
            timedOut = true;
        }
    }
};
} // namespace autoplay
