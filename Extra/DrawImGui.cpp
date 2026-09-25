//
// DrawImGui.hpp
//
// Support for rendering Draw instances within ImGui windows
//
// Andrew Willmott
//

#include "DrawImGui.hpp"

#define IM_VEC2_CLASS_EXTRA                                             \
        ImVec2(const Vec2f& v) { x = v.x; y = v.y; }                    \
        operator Vec2f() const { return Vec2f(x,y); }

#define IM_VEC4_CLASS_EXTRA                                             \
        ImVec4(const Vec4f& v) { x = v.x; y = v.y; z = v.z; w = v.w; }  \
        operator Vec4f() const { return Vec4f(x,y,z,w); }

#include "imgui.h"

using namespace DD;

void ImGui::SetFont(Draw* draw, ImFontBaked* drawFont)
{
    const int start = 32;
    const int end   = 128;

    Array<DrawGlyph> glyphs(end - start);

    for (int i = start; i < end; i++)
    {
        const ImFontGlyph* imguiGlyph = drawFont->FindGlyph(i);
        if (!imguiGlyph)
            continue;

        DrawGlyph& glyph = glyphs[i - start];
        glyph.w  = imguiGlyph->AdvanceX;

        glyph.x0 = imguiGlyph->X0;
        glyph.x1 = imguiGlyph->X1;
        glyph.y0 = imguiGlyph->Y0;
        glyph.y1 = imguiGlyph->Y1;

        glyph.s0 = imguiGlyph->U0;
        glyph.s1 = imguiGlyph->U1;

        glyph.t0 = imguiGlyph->V0;
        glyph.t1 = imguiGlyph->V1;
    }

    float height = drawFont->Size;

    draw->SetFontTable(height, start, size_i(glyphs), 0, glyphs.data());
}

void ImGui::DrawPane(Draw* draw, float scale)
{
    DrawPane(draw, scale, ImGui::GetColorU32(ImGuiCol_FrameBg));
}

void ImGui::DrawPane(Draw* draw, float scale, uint32_t bgr)
{
    Vec2f canvasSize = draw->ScreenSize() * scale;

    ImGui::Dummy(canvasSize);

    if (!ImGui::IsItemVisible())
        return;

    Vec2f cp0 = ImGui::GetItemRectMin();
    Vec2f cp1 = ImGui::GetItemRectMax();

    ImDrawList* drawList = ImGui::GetWindowDrawList();

    drawList->PushClipRect(cp0, cp1, true);

    if (bgr)
    {
        drawList->PrimReserve(6, 4);
        drawList->PrimRect(cp0, cp1, bgr);
    }

    ImVec2 whiteUV = ImGui::GetFontTexUvWhitePixel();
    Vec2f halfCanvasSize = canvasSize * 0.5f;

    Mat4f worldToClip = draw->WorldToClip();

    int count = 0;
    int stride = 0;
    const uint8_t* data = nullptr;

    if (draw->RenderData(kDrawTris3D, &count, &stride, &data))
    {
        const DrawVertex3D* vertices = (const DrawVertex3D*) data;

        drawList->PrimReserve(count, count);
        int vertexIndex = drawList->_VtxCurrentIdx;

        for (int i = 0; i < count; i++)
        {
            drawList->_IdxWritePtr[i] = vertexIndex++;

            Vec3f v = HProj(vertices[i].mPosition, worldToClip);
            Vec2f c = v.xy;
            Vec2f p = cp0 + Vec2f(1 + c.x, 1 - c.y) * halfCanvasSize;

            drawList->_VtxWritePtr[i].pos = p;
            drawList->_VtxWritePtr[i].uv  = whiteUV;
            drawList->_VtxWritePtr[i].col = vertices[i].mColour.u32;
        }

        drawList->_VtxCurrentIdx += count;
        drawList->_VtxWritePtr += count;
        drawList->_IdxWritePtr += count;

        drawList->CmdBuffer.back().UserCallbackData = draw;
    }

    if (draw->RenderData(kDrawLines3D, &count, &stride, &data))
    {
        const DrawVertex3D* vertices = (const DrawVertex3D*) data;

        drawList->PrimReserve(3 * count, 2 * count);
        int vertexIndex = drawList->_VtxCurrentIdx;

        for (int i = 0; i < count / 2; i++)
        {
            Vec3f v0 = HProj(vertices[0].mPosition, worldToClip);
            Vec3f v1 = HProj(vertices[1].mPosition, worldToClip);
            Vec2f c0 = v0.xy;
            Vec2f c1 = v1.xy;

            Vec2f p0 = cp0 + Vec2f(1 + c0.x, 1 - c0.y) * halfCanvasSize;
            Vec2f p1 = cp0 + Vec2f(1 + c1.x, 1 - c1.y) * halfCanvasSize;

            Vec2f dx = p1 - p0;
            Vec2f dy = cross(dx);

            dy *= 0.5f / len(dy);

            drawList->_VtxWritePtr[0].pos = p0 - dy;
            drawList->_VtxWritePtr[0].uv  = whiteUV;
            drawList->_VtxWritePtr[0].col = vertices[0].mColour.u32;

            drawList->_VtxWritePtr[1].pos = p0 - dy + dx;
            drawList->_VtxWritePtr[1].uv  = whiteUV;
            drawList->_VtxWritePtr[1].col = vertices[1].mColour.u32;

            drawList->_VtxWritePtr[2].pos = p0 + dy;
            drawList->_VtxWritePtr[2].uv  = whiteUV;
            drawList->_VtxWritePtr[2].col = vertices[0].mColour.u32;

            drawList->_VtxWritePtr[3].pos = p0 + dy + dx;
            drawList->_VtxWritePtr[3].uv  = whiteUV;
            drawList->_VtxWritePtr[3].col = vertices[1].mColour.u32;

            vertices += 2;

            drawList->_IdxWritePtr[0] = vertexIndex + 0;
            drawList->_IdxWritePtr[1] = vertexIndex + 1;
            drawList->_IdxWritePtr[2] = vertexIndex + 2;
            drawList->_IdxWritePtr[3] = vertexIndex + 2;
            drawList->_IdxWritePtr[4] = vertexIndex + 1;
            drawList->_IdxWritePtr[5] = vertexIndex + 3;

            vertexIndex += 4;

            drawList->_VtxCurrentIdx += 4;
            drawList->_VtxWritePtr   += 4;
            drawList->_IdxWritePtr   += 6;
        }

        drawList->CmdBuffer.back().UserCallbackData = draw;
    }

    if (draw->RenderData(kDrawText3D, &count, &stride, &data))
    {
        const DrawVertexText2D* vertices = (const DrawVertexText2D*) data;

        drawList->PrimReserve(6 * count / 4, count);

        for (int i = 0; i < count; i++)
        {
            Vec2f c = vertices[i].mCoord;
            Vec2f p = cp0 + Vec2f(1 + c.x, 1 - c.y) * halfCanvasSize;

            drawList->_VtxWritePtr[i].pos = p;
            drawList->_VtxWritePtr[i].uv  = vertices[i].mUV;
            drawList->_VtxWritePtr[i].col = vertices[i].mColour.u32;
        }
        drawList->_VtxWritePtr += count;

        int vertexIndex = drawList->_VtxCurrentIdx;

        for (int i = 0; i < count / 4; i++)
        {
            drawList->_IdxWritePtr[0] = vertexIndex + 0;
            drawList->_IdxWritePtr[1] = vertexIndex + 1;
            drawList->_IdxWritePtr[2] = vertexIndex + 2;
            drawList->_IdxWritePtr[3] = vertexIndex + 2;
            drawList->_IdxWritePtr[4] = vertexIndex + 3;
            drawList->_IdxWritePtr[5] = vertexIndex + 0;

            vertexIndex += 4;

            drawList->_IdxWritePtr += 6;
        }
        drawList->_VtxCurrentIdx += count;

        drawList->CmdBuffer.back().UserCallbackData = draw;
    }

    if (draw->RenderData(kDrawTris2D, &count, &stride, &data))
    {
        const DrawVertex2D* vertices = (const DrawVertex2D*) data;

        drawList->PrimReserve(count, count);
        int vertexIndex = drawList->_VtxCurrentIdx;

        for (int i = 0; i < count; i++)
        {
            drawList->_IdxWritePtr[i] = vertexIndex++;

            // TODO: worth having an emit flag for this? Sometimes cheaper to do in shader anyway
            Vec2f c = vertices[i].mCoord;
            Vec2f p = cp0 + Vec2f(1 + c.x, 1 - c.y) * halfCanvasSize;

            drawList->_VtxWritePtr[i].pos = p;
            drawList->_VtxWritePtr[i].uv  = whiteUV;
            drawList->_VtxWritePtr[i].col = vertices[i].mColour.u32;
        }

        drawList->_VtxCurrentIdx += count;
        drawList->_VtxWritePtr += count;
        drawList->_IdxWritePtr += count;

        drawList->CmdBuffer.back().UserCallbackData = draw;
    }

    if (draw->RenderData(kDrawLines2D, &count, &stride, &data))
    {
        const DrawVertex2D* vertices = (const DrawVertex2D*) data;

        drawList->PrimReserve(3 * count, 2 * count);
        int vertexIndex = drawList->_VtxCurrentIdx;

        for (int i = 0; i < count / 2; i++)
        {
            Vec2f c0 = vertices[0].mCoord;
            Vec2f c1 = vertices[1].mCoord;

            Vec2f p0 = cp0 + Vec2f(1 + c0.x, 1 - c0.y) * halfCanvasSize;
            Vec2f p1 = cp0 + Vec2f(1 + c1.x, 1 - c1.y) * halfCanvasSize;

            Vec2f dx = p1 - p0;
            Vec2f dy = cross(dx);

            dy *= 0.5f / len(dy);

            drawList->_VtxWritePtr[0].pos = p0 - dy;
            drawList->_VtxWritePtr[0].uv  = whiteUV;
            drawList->_VtxWritePtr[0].col = vertices[0].mColour.u32;

            drawList->_VtxWritePtr[1].pos = p0 - dy + dx;
            drawList->_VtxWritePtr[1].uv  = whiteUV;
            drawList->_VtxWritePtr[1].col = vertices[1].mColour.u32;

            drawList->_VtxWritePtr[2].pos = p0 + dy;
            drawList->_VtxWritePtr[2].uv  = whiteUV;
            drawList->_VtxWritePtr[2].col = vertices[0].mColour.u32;

            drawList->_VtxWritePtr[3].pos = p0 + dy + dx;
            drawList->_VtxWritePtr[3].uv  = whiteUV;
            drawList->_VtxWritePtr[3].col = vertices[1].mColour.u32;

            vertices += 2;

            drawList->_IdxWritePtr[0] = vertexIndex + 0;
            drawList->_IdxWritePtr[1] = vertexIndex + 1;
            drawList->_IdxWritePtr[2] = vertexIndex + 2;
            drawList->_IdxWritePtr[3] = vertexIndex + 2;
            drawList->_IdxWritePtr[4] = vertexIndex + 1;
            drawList->_IdxWritePtr[5] = vertexIndex + 3;

            vertexIndex += 4;

            drawList->_VtxCurrentIdx += 4;
            drawList->_VtxWritePtr   += 4;
            drawList->_IdxWritePtr   += 6;
        }

        drawList->CmdBuffer.back().UserCallbackData = draw;
    }

    if (draw->RenderData(kDrawText2D, &count, &stride, &data))
    {
        // Expecting quads from UIDrawSetup()
        const DrawVertexText2D* vertices = (const DrawVertexText2D*) data;

        drawList->PrimReserve(6 * count / 4, count);

        for (int i = 0; i < count; i++)
        {
            Vec2f c = vertices[i].mCoord;
            Vec2f p = cp0 + Vec2f(1 + c.x, 1 - c.y) * halfCanvasSize;

            drawList->_VtxWritePtr[i].pos = p;
            drawList->_VtxWritePtr[i].uv  = vertices[i].mUV;
            drawList->_VtxWritePtr[i].col = vertices[i].mColour.u32;
        }
        drawList->_VtxWritePtr += count;

        int vertexIndex = drawList->_VtxCurrentIdx;

        for (int i = 0; i < count / 4; i++)
        {
            drawList->_IdxWritePtr[0] = vertexIndex + 0;
            drawList->_IdxWritePtr[1] = vertexIndex + 1;
            drawList->_IdxWritePtr[2] = vertexIndex + 2;
            drawList->_IdxWritePtr[3] = vertexIndex + 2;
            drawList->_IdxWritePtr[4] = vertexIndex + 3;
            drawList->_IdxWritePtr[5] = vertexIndex + 0;

            vertexIndex += 4;

            drawList->_IdxWritePtr += 6;
        }
        drawList->_VtxCurrentIdx += count;

        drawList->CmdBuffer.back().UserCallbackData = draw;
    }

    drawList->PopClipRect();
}

Vec2f ImGui::DrawMouse(Draw*, float scale)
{
    return (Vec2f(ImGui::GetIO().MousePos) - Vec2f(ImGui::GetCursorScreenPos())) / scale;
}

bool ImGui::DragHandle(Draw* dd, Vec2f* handle, float r, float scale)
{
    bool result = false;

    if (r <= 0.0f)
        return result;

    Mat3f handleTransform = dd->Transform2D();
    Vec2f p = HApply(*handle, handleTransform) * scale;

    float sx = len(handleTransform.x.xy);
    float sy = len(handleTransform.y.xy);
    float pr = r * vl_max(sx, sy) * scale;

    ImGui::PushID(handle);

    Vec2f panePos = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(panePos + p - Vec2f(pr));
    ImGui::InvisibleButton("Handle", Vec2f(pr * 2.0f));

    if (ImGui::IsItemActive())
    {
        ImGuiIO& io = ImGui::GetIO();

        Vec2f delta = io.MousePos;
        delta -= io.MouseClickedPos[0];
        io.MouseClickedPos[0] = io.MousePos;

        *handle += delta / scale * inv(handleTransform.AsMat2());

        result = true;
    }

    ImGui::SetCursorScreenPos(panePos);
    ImGui::PopID();

    return result;
}
