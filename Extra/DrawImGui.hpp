//
// DrawImGui.hpp
//
// Support for rendering Draw instances within ImGui windows
//
// Andrew Willmott
//

#ifndef HL_DRAW_IMGUI_H
#define HL_DRAW_IMGUI_H

#include "Draw.hpp"

struct ImFontBaked;

namespace ImGui
{
    // Support for rendering within ImGui windows
    void  SetFont(DD::Draw* draw, ImFontBaked* drawFont);  // Call whenever the given font changes. (E.g., check df->BakedId)

    void  DrawPane(DD::Draw* draw, float scale = 1.0f);         // Show given 'draw' canvas as a pane, using current frame background colour.
    void  DrawPane(DD::Draw* draw, float scale, uint32_t bgr);  // Show given 'draw' canvas with scale and background clear (0 for none)

    Vec2f DrawMouse(DD::Draw* draw, float scale = 1.0f);    // Returns mouse coordinate relative to draw canvas.

    bool  DragHandle(DD::Draw* dd, Vec2f* pos, float r, float scale = 1.0f);  // Allow interaction with virtual handle of radius 'r' at 'pos'
}

#endif
