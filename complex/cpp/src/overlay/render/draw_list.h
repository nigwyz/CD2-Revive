#pragma once

#include "overlay/render/canvas.h"

namespace troy::render {

// Primitive helpers on a Canvas. Sizes are in pixels unless stated otherwise.
float TextWidth(const char* text, float px_size);
void Text(Canvas& cv, ImVec2 pos, ImU32 col, float px_size, const char* text, bool centered = false, bool shadow = true);
void Line(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 col, float thick = 1.0f);
void Rect(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 col, float thick = 1.0f);
void RectFilled(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 col);
void RectFilledGradient(Canvas& cv, ImVec2 a, ImVec2 b, ImU32 top, ImU32 bottom);
void Circle(Canvas& cv, ImVec2 c, float radius, ImU32 col, float thick = 1.5f);
void CircleFilled(Canvas& cv, ImVec2 c, float radius, ImU32 col);

// Draws a horizontal HP bar between a..b (width) with background and colour by fraction.
void Bar(Canvas& cv, ImVec2 a, ImVec2 b, float frac, ImU32 fg, ImU32 bg);

}  // namespace troy::render
