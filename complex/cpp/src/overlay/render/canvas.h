#pragma once

#include "common/protocol.h"
#include "imgui.h"

namespace troy::render {

// Thin drawing surface over an ImDrawList. Converts between the three coordinate spaces:
//  - design units: 1334x750, origin bottom-left (the Cocos layer used by the Python build)
//  - normalized: 0..1, origin top-left (what the agent sends over the bridge)
//  - pixels: ImGui display pixels (backbuffer size, DPI independent)
struct Canvas {
    ImDrawList* dl = nullptr;
    float w = 0.0f;
    float h = 0.0f;

    bool Valid() const { return dl != nullptr && w > 1.0f && h > 1.0f; }

    // normalized (0..1, top-left origin) -> pixels
    ImVec2 N(float u, float v) const { return ImVec2(u * w, v * h); }

    // design units (1334x750, bottom-left origin) -> pixels
    ImVec2 D(float dx, float dy) const {
        return ImVec2(dx / protocol::kDesignWidth * w, (1.0f - dy / protocol::kDesignHeight) * h);
    }

    // design length -> pixels
    float S(float design_len) const { return design_len / protocol::kDesignWidth * w; }
};

}  // namespace troy::render
