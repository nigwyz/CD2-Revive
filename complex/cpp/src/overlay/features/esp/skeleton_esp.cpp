#include "overlay/features/esp/skeleton_esp.h"

#include "overlay/render/draw_list.h"

#include <algorithm>

namespace troy::features::esp {
namespace {

struct Joint {
    float u;
    float v;  // 0 = feet, 1 = crown (design v24 table)
};

constexpr Joint kNeck = {0.0f, 0.84f};
constexpr Joint kPelvis = {0.0f, 0.50f};
constexpr Joint kShL = {-0.20f, 0.80f};
constexpr Joint kShR = {0.20f, 0.80f};
constexpr Joint kElL = {-0.26f, 0.63f};
constexpr Joint kElR = {0.26f, 0.63f};
constexpr Joint kHaL = {-0.23f, 0.47f};
constexpr Joint kHaR = {0.23f, 0.47f};
constexpr Joint kHipL = {-0.11f, 0.48f};
constexpr Joint kHipR = {0.11f, 0.48f};
constexpr Joint kKnL = {-0.13f, 0.27f};
constexpr Joint kKnR = {0.13f, 0.27f};
constexpr Joint kFtL = {-0.10f, 0.02f};
constexpr Joint kFtR = {0.10f, 0.02f};

}  // namespace

void DrawSkeleton(render::Canvas& cv, const float box[4], ImU32 col, float thickness) {
    if (!cv.Valid()) return;
    const ImVec2 tl = cv.N(box[0], box[1]);
    const ImVec2 br = cv.N(box[2], box[3]);
    const float w = br.x - tl.x;
    const float h = br.y - tl.y;
    if (w < cv.S(8.0f) || h < cv.S(22.0f)) return;  // too small to be readable (design units)
    const float cx = (tl.x + br.x) * 0.5f;
    const float bottom = br.y;

    auto P = [&](const Joint& j) { return ImVec2(cx + j.u * w, bottom - j.v * h); };
    auto L = [&](const Joint& a, const Joint& b) { render::Line(cv, P(a), P(b), col, thickness); };

    // head ring
    const float head_r = std::max(cv.S(2.0f), std::min(h * 0.075f, w * 0.20f));
    render::Circle(cv, ImVec2(cx, bottom - 0.90f * h), head_r, col, thickness);

    L(kNeck, kPelvis);
    L(kShL, kShR);
    L(kNeck, kShL);
    L(kNeck, kShR);
    L(kShL, kElL);
    L(kElL, kHaL);
    L(kShR, kElR);
    L(kElR, kHaR);
    L(kPelvis, kHipL);
    L(kPelvis, kHipR);
    L(kHipL, kKnL);
    L(kKnL, kFtL);
    L(kHipR, kKnR);
    L(kKnR, kFtR);
}

}  // namespace troy::features::esp
