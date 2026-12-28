#pragma once
namespace guideline {
// Manual prediction only needs a live, enabled local striker. Golden Shot and
// tutorial layouts may place it off a normal baseline or omit baselines entirely.
// This is deliberately NOT used to authorize an automated move/release.
inline bool mayPreview(bool localEnabled,bool animating,bool strikerValid,bool pendingShot) {
    return localEnabled && !animating && strikerValid && !pendingShot;
}
}
