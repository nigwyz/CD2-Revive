#pragma once

#include <cmath>

namespace troy::math {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Rect {
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
    float Width() const { return x1 - x0; }
    float Height() const { return y1 - y0; }
    float CenterX() const { return (x0 + x1) * 0.5f; }
    float CenterY() const { return (y0 + y1) * 0.5f; }
    bool Valid() const { return x1 > x0 && y1 > y0; }
    bool Overlaps(const Rect& o) const {
        return !(o.x1 < x0 || o.x0 > x1 || o.y1 < y0 || o.y0 > y1);
    }
};

inline float Clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float Length2(float x, float y) { return std::sqrt(x * x + y * y); }
inline float Length3(float x, float y, float z) { return std::sqrt(x * x + y * y + z * z); }

float Distance3(const Vec3& a, const Vec3& b);
float Distance2(const Vec2& a, const Vec2& b);
Vec3 Normalize3(const Vec3& v);

}  // namespace troy::math
