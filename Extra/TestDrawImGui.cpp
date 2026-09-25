//
// TestDrawImGui.cpp
//
// Test of ImGui rendering/interaction, intended to be called from within a
// window.
//
// Andrew Willmott
//

#include "imgui.h"

#include "DrawImGui.hpp"
#include "TestDraw.hpp"

using namespace DD;

namespace
{
    Draw sDraw(1024, 768);
    ImGuiID sDrawFontID = 0;
}

void TestDrawImGui()
{
    Draw* draw = &sDraw;

    draw->SetRenderOptions(kDrawRenderNoPremulAlpha); // stock imgui is standard blending only.

    static float drawScale = 1.0f;
    ImGui::SliderFloat("Draw Pane Scale", &drawScale, 0.1f, 2.0f);

    static bool use3D = false;
    ImGui::Checkbox("3D", &use3D);

    const Mat3f drawTransform2 = HRAbout3f(Scale2f(0.4f) * RRot2f(0.4), draw->ScreenSize() * 0.5f) * HRTrans3f({ 50, 20 });
    static bool useDrawTransform2 = false;
    ImGui::Checkbox("Apply Transform2", &useDrawTransform2);

    const Mat4f drawTransform3 = HRScaleRotTrans4f(0.4f, RRot3f(vl_z, 0.4), { 2, 4, 4 });
    static bool useDrawTransform3 = false;
    if (use3D)
        ImGui::Checkbox("Apply Transform3", &useDrawTransform3);

    static bool transformLabel = false;
    ImGui::Checkbox("Transform Labels", &transformLabel);

    if (useDrawTransform2)
        PushTransform(draw, drawTransform2);
    if (useDrawTransform3)
        PushTransform(draw, drawTransform3);

    if (use3D)
    {
        static bool anim3D = true;
        ImGui::Checkbox("Rotate Camera", &anim3D);

        Mat4f cameraToWorld = HRTrans4f({0, 0, 40}) * HRRot4f(vl_x, vl_quarterPi);
        float aspect = draw->ScreenSize().x / draw->ScreenSize().y;
        Mat4f cameraToClip = HRPersp4f(45.0f * aspect, 45.0f, 1.0f, 300.0f);
        Mat4f worldToClip = InvHRRigid(cameraToWorld) * cameraToClip;

        double t = anim3D ? ImGui::GetTime() : 0.0;
        draw->SetWorldToClip(HRRot4f(vl_z, float(t * 0.25)) * worldToClip);

        TestDraw3D(draw, transformLabel);
    }
    else
        TestDraw2D(draw, transformLabel);

    const float kHandleRadius = 10.0f;
    static Vec2f handlePos = {40, 40};
    static Mat3f handlePosTransform;

    static bool showHandle = false;
    ImGui::Checkbox("Show Handle", &showHandle);

    static bool handleTransform = false;
    if (showHandle)
    {
        if (ImGui::Checkbox("Transform Handle", &handleTransform))
        {
            if (handleTransform)
                handlePosTransform = HRAbout3f(Scale2f({2, 3}) * RRot2f(0.6), handlePos) * HRTrans3f({20, -20});
            else
                handlePos = HApply(handlePos, handlePosTransform) - Vec2f(20, -20);
        }
    }

    // Test clipping
    SetHue(draw, 30);
    FillRect(draw, -20, -20, 2, 2);

    if (ImGui::BeginChild("##Draw", ImGui::GetContentRegionAvail(), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
    {
        // Test helpers
        if (showHandle)
        {
            Vec2f cp = ImGui::DrawMouse(draw, drawScale);

            if (useDrawTransform2)
                cp = HApply(cp, InvHRRigid(drawTransform2));

            SetHue(draw, kHueOrange);
            DrawCircle(draw, cp, 5.0f);

            if (handleTransform)
                PushTransform(draw, handlePosTransform);

            DrawTextRect label;
            label.mBorderColour = kColourWhite;
            label.mBorderPad = 5.0f;
            label.Print("Drag me!");
            label.mUseTransform = transformLabel;

            label.DrawText(draw, handlePos, {50, 0});

            if (ImGui::DragHandle(draw, &handlePos, kHandleRadius, drawScale))
                SetHue(draw, kHueMagenta);
            else
                SetHue(draw, kHueLime);

            SetAlpha(draw, 0.75f);
            FillSquare(draw, handlePos, kHandleRadius);
            SetGrey(draw, 0);
            DrawSquare(draw, handlePos, kHandleRadius);

            if (handleTransform)
                PopTransform2(draw);
        }

        // Set up font if necessary and render!
        ImFontBaked* drawFont = ImGui::GetFont()->GetFontBaked(ImGui::GetStyle().FontSizeBase);

        if (drawFont->BakedId != sDrawFontID)
        {
            ImGui::SetFont(&sDraw, drawFont);
            sDrawFontID = drawFont->BakedId;
        }

        ImGui::DrawPane(&sDraw, drawScale);
    }

    if (useDrawTransform2)
        PopTransform(draw, drawTransform2);
    if (useDrawTransform3)
        PopTransform(draw, drawTransform3);

    draw->Clear();
    ImGui::EndChild();
}
