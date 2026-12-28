#pragma once

#include <cmath>
#include <vector>

namespace guideline {
struct Point { float x, y; };

// Clip only the initial, inside-striker portion. Later rebounds are retained,
// even if they travel behind the starting striker or re-enter its old position.
inline std::vector<Point> frontRimPath(const std::vector<Point>& path,
                                     Point center, float radius) {
    std::vector<Point> result;
    if (path.size() < 2 || !std::isfinite(radius) || radius < 0) return result;
    for (const auto& p : path) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) return result;
    }
    const float r2 = radius * radius;
    for (size_t i = 1; i < path.size(); ++i) {
        const Point b = path[i];
        const float bx = b.x - center.x, by = b.y - center.y;
        if (bx * bx + by * by <= r2) continue;
        const Point a = path[i - 1];
        const float ax = a.x - center.x, ay = a.y - center.y;
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float aa = dx * dx + dy * dy;
        if (aa <= 1e-8f) continue;
        const float bb = 2 * (ax * dx + ay * dy);
        const float cc = ax * ax + ay * ay - r2;
        const float disc = bb * bb - 4 * aa * cc;
        if (disc < 0) return result;
        const float t = (-bb + std::sqrt(disc)) / (2 * aa);
        if (t < 0 || t > 1) return result;
        result.push_back({a.x + t * dx, a.y + t * dy});
        result.insert(result.end(), path.begin() + i, path.end());
        break;
    }
    return result;
}
} // namespace guideline
