#pragma once
#include <cmath>

namespace board_projection {
// Native kmMat4 uses OpenGL column-major order. EGL/ImGui coordinates cover
// the full surface; GL's viewport already includes safe-area origin and size.
inline bool project(const float* m, const int* viewport, float surfaceHeight,
                    double worldX, double worldY, float& x, float& y) {
    if (!m || !viewport || viewport[2] <= 0 || viewport[3] <= 0 ||
        !std::isfinite(surfaceHeight) || surfaceHeight <= 0) return false;
    const double w = m[3] * worldX + m[7] * worldY + m[15];
    const double cx = m[0] * worldX + m[4] * worldY + m[12];
    const double cy = m[1] * worldX + m[5] * worldY + m[13];
    if (!std::isfinite(w) || w <= 1e-8 || !std::isfinite(cx) || !std::isfinite(cy)) return false;
    x = viewport[0] + (cx / w + 1.0) * 0.5 * viewport[2];
    y = surfaceHeight - (viewport[1] + (cy / w + 1.0) * 0.5 * viewport[3]);
    return std::isfinite(x) && std::isfinite(y);
}
} // namespace board_projection
