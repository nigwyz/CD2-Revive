#include "overlay/render/draw_list.h"

#include <cstring>

namespace troy::render {

float TextWidth(const char* text, float px_size) {
    if (!text || !text[0]) return 0.0f;
    ImGuiIO& io = ImGui::GetIO();
    ImFont* font = io.Fonts->Fonts.empty() ? nullptr : io.Fonts->Fonts[0];
    if (!font) return static_cast<float>(std::strlen(text)) * px_size * 0.55f;
    const ImVec2 sz = font->CalcTextSizeA(px_size, 1e9f, 0.0f, text);
    return sz.x;
}

void Text(Canvas& cv, ImVec2 pos, ImU32 col, float px_size, const char* text, bool centered, bool shadow) {
    if (!cv.Valid() || !text || !text[0]) return;
    ImFont* font = ImGui::GetFont();
    if (!font) return;
    float x = pos.x;
    if (centered) x -= TextWidth(text, px_size) * 0.5f;
    const float off = px_size * 0.085f;
    if (shadow) {
        cv.dl->AddText(font, px_size, ImVec2(x + off, pos.y + off), IM_COL32(0, 0, 0, 190), text);
    }
    cv.dl->AddText(font, px_size, ImVec2(x, pos.y), col, text);
}

void Line(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 col, float thick) {
    if (!cv.Valid()) return;
    cv.dl->AddLine(a, b, col, thick);
}

void Rect(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 col, float thick) {
    if (!cv.Valid()) return;
    cv.dl->AddRect(a, b, col, 0.0f, 0, thick);
}

void RectFilled(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 col) {
    if (!cv.Valid()) return;
    cv.dl->AddRectFilled(a, b, col);
}

void RectFilledGradient(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 top, ImU32 bottom) {
    if (!cv.Valid()) return;
    cv.dl->AddRectFilledMultiColor(a, b, top, top, bottom, bottom);
}

void Circle(Canvas& cv, ImVec2 c, float radius, ImU32 col, float thick) {
    if (!cv.Valid()) return;
    cv.dl->AddCircle(c, radius, col, 0, thick);
}

void CircleFilled(Canvas& cv, ImVec2 c, float radius, ImU32 col) {
    if (!cv.Valid()) return;
    cv.dl->AddCircleFilled(c, radius, col, 0);
}

void Bar(Canvas& cv, ImVec2 a, ImVec2 b, float frac, ImU32 fg, ImU32 bg) {
    if (!cv.Valid()) return;
    RectFilled(cv, a, b, bg);
    if (frac > 0.0f) {
        const float x1 = a.x + (b.x - a.x) * (frac > 1.0f ? 1.0f : frac);
        RectFilled(cv, a, ImVec2(x1, b.y), fg);
    }
}

}  // namespace troy::render
