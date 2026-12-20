#pragma once

#include "overlay/render/canvas.h"

namespace troy::features::radar {

struct RadarGeom {
    float cx = 108.0f;  // design units (origin bottom-left)
    float cy = 142.0f;
    float radius = 68.0f;
};

// Clamps a radar-plane point to the disc of radius max_r; returns true when it was clamped to the rim.
bool ClampToDisc(float& x, float& y, float max_r);

// Draws a small chevron (altitude tick) at a pixel position pointing up or down.
void Chevron(render::Canvas& cv, ImVec2 at_px, float size_px, bool up, ImU32 col, float thick = 1.4f);

}  // namespace troy::features::radar
