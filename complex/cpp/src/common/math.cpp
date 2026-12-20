#include "common/math.h"

namespace troy::math {

float Distance3(const Vec3& a, const Vec3& b) {
    return Length3(a.x - b.x, a.y - b.y, a.z - b.z);
}

float Distance2(const Vec2& a, const Vec2& b) {
    return Length2(a.x - b.x, a.y - b.y);
}

Vec3 Normalize3(const Vec3& v) {
    const float len = Length3(v.x, v.y, v.z);
    if (len < 1e-6f) return Vec3{0.0f, 0.0f, 1.0f};
    const float inv = 1.0f / len;
    return Vec3{v.x * inv, v.y * inv, v.z * inv};
}

}  // namespace troy::math
