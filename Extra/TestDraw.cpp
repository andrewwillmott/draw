//
// TestDraw.cpp
//
// Tests for Draw* functionality
//
// Andrew Willmott
//

#include "TestDraw.hpp"

#ifdef HL_DEFS_H
    #include "Math/Bounds2.hpp"
    #include "Math/Bounds3.hpp"
    #include "Math/Geometry.hpp"
    #include "Math/Transform2.hpp"
    #include "Math/Transform3.hpp"
#endif

using namespace DD;

// --- 2D ---------------------------------------------------------------------

void DD::TestDraw2D(Draw* dd, bool transformLabels)
{
    const float kStepX  = 90.0f;
    const float kStepY  = 90.0f;
    const float kRadius = 25.0f;

    float x = 30.0f;
    float y = 60.0f;

    dd->Push();

    SetGrey(dd, 0.5f);
    FillRect(dd, Vec2f(vl_0), dd->ScreenSize());

    // --- Colour utilities ----------------------------------------------------

    SetColour(dd, 1.0f, 0.3f, 0.1f);
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetColour(dd, Vec3f(0.2f, 0.6f, 1.0f));
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetHue(dd, kHueOrange);
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetHSV(dd, Vec3f(280.0f, 0.7f, 0.9f));
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetLabelColour(dd, 4);
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetGrey(dd, 0.6f);
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetLabelGrey(dd, 4);
    FillCircle(dd, x, y, kRadius);

    const float kSwatchAlpha = 0.35f;

    x += kStepX;
    SetColour(dd, kColourWhite);
    SetAlpha(dd, kSwatchAlpha);
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetColourAlpha(dd, 1.0f, 0.0f, 0.5f, kSwatchAlpha);
    FillCircle(dd, x, y, kRadius);

    x += kStepX;
    SetColourAlpha(dd, Vec4f(0.1f, 1.0f, 0.2f, kSwatchAlpha));
    FillCircle(dd, x, y, kRadius);

    dd->Pop();

    // --- Lines -----------------------------------------------------------

    x = 10.0f;
    y += kStepY;

    SetColour(dd, kColourWhite);
    DrawLine(dd, x, y, x + 70.0f, y + 50.0f);

    x += kStepX;
    FillLine(dd, x, y, x + 70.0f, y + 50.0f, 5.0f);

    x += kStepX;
    Vec2f lineStripPts[] = {{x, y + 50.0f}, {x + 20.0f, y}, {x + 45.0f, y + 50.0f}, {x + 70.0f, y}};
    DrawLineStrip(dd, HL_SIZE(lineStripPts), lineStripPts);

    x += kStepX;
    Vec2f fillStripPts[] = { Vec2f(x, y + 50.0f), Vec2f(x + 20.0f, y), Vec2f(x + 45.0f, y + 50.0f), Vec2f(x + 70.0f, y) };
    FillLineStrip(dd, HL_SIZE(fillStripPts), fillStripPts, 5.0f);

    x += kStepX;
    Vec2f lineLoopPts[] = { Vec2f(x, y), Vec2f(x + 60.0f, y), Vec2f(x + 60.0f, y + 50.0f), Vec2f(x, y + 50.0f) };
    DrawLineLoop(dd, HL_SIZE(lineLoopPts), lineLoopPts);

    x += kStepX;
    Vec2f fillLoopPts[] = { Vec2f(x, y), Vec2f(x + 60.0f, y), Vec2f(x + 60.0f, y + 50.0f), Vec2f(x, y + 50.0f) };
    FillLineLoop(dd, HL_SIZE(fillLoopPts), fillLoopPts, 5.0f);

    y += kStepY / 2;

    // --- Squares & rects ---------------------------------------------------

    x = 30.0f;
    y += kStepY;

    SetColour(dd, kColourGreen);
    DrawSquare(dd, Vec2f(x, y), 25.0f);

    x += kStepX;
    FillSquare(dd, Vec2f(x, y), 25.0f);

    x += kStepX;
    DrawRect(dd, x - 30.0f, y - 20.0f, x + 30.0f, y + 20.0f);

    x += kStepX;
    FillRect(dd, x - 30.0f, y - 20.0f, x + 30.0f, y + 20.0f);

    x += kStepX;
    Vec2f drawCorners[4] =
    {
        Vec2f(x - 30.0f, y - 20.0f), Vec2f(x + 30.0f, y - 20.0f), Vec2f(x - 40.0f, y + 20.0f), Vec2f(x + 20.0f, y + 20.0f)
    };
    DrawRect(dd, drawCorners);

    x += kStepX;
    Vec2f fillCorners[4] =
    {
        Vec2f(x - 30.0f, y - 20.0f), Vec2f(x + 30.0f, y - 20.0f), Vec2f(x - 40.0f, y + 20.0f), Vec2f(x + 20.0f, y + 20.0f)
    };
    FillRect(dd, fillCorners);

#ifdef HL_DEFS_H
    x += kStepX;
    Bounds2 drawBounds(Vec2f(x - 30.0f, y - 20.0f), Vec2f(x + 30.0f, y + 20.0f));
    DrawRect(dd, drawBounds);

    x += kStepX;
    Bounds2 fillBounds(Vec2f(x - 30.0f, y - 20.0f), Vec2f(x + 30.0f, y + 20.0f));
    FillRect(dd, fillBounds);

    const float kOBAngle2D = 0.4f;

    x += kStepX;
    Transform2 obXform;
    obXform.SetRot(kOBAngle2D);
    obXform.SetTrans(Vec2f(x, y));

    OrientedBox2 drawOB(obXform, Bounds2(Vec2f(-30.0f, -20.0f), Vec2f(30.0f, 20.0f)));
    DrawRect(dd, drawOB);

    x += kStepX;
    obXform.SetTrans(Vec2f(x, y));
    OrientedBox2 fillOB(obXform, Bounds2(Vec2f(-30.0f, -20.0f), Vec2f(30.0f, 20.0f)));
    FillRect(dd, fillOB);
#endif

    // --- Circles -------------------------------------------------------------

    x = 30.0f;
    y += kStepY;

    SetColour(dd, kColourOrange);
    DrawCircle(dd, x, y + 20.0f, kRadius);

    x += kStepX;
    FillCircle(dd, x, y + 20.0f, kRadius);

    x += kStepX;
    DrawRing(dd, x, y + 20.0f, kRadius, 6.0f);

    x += kStepX;
    FillRing(dd, x, y + 20.0f, kRadius, 6.0f);

    // --- Triangles -----------------------------------------------------------

    x = 15.0f;
    y += kStepY;

    SetColour(dd, kColourYellow);
    DrawTriangle(dd, Vec2f(x, y + 40.0f), Vec2f(x + 40.0f, y), Vec2f(x + 80.0f, y + 40.0f));

    x += kStepX;
    FillTriangle(dd, Vec2f(x, y + 40.0f), Vec2f(x + 40.0f, y), Vec2f(x + 80.0f, y + 40.0f));

    x += kStepX;
    DrawTriangle(dd, Vec2f(x, y + 40.0f), Colour(1.0f, 0.0f, 0.0f), Vec2f(x + 40.0f, y), Colour(0.0f, 1.0f, 0.0f), Vec2f(x + 80.0f, y + 40.0f), Colour(0.0f, 0.0f, 1.0f));

    x += kStepX;
    FillTriangle(dd, Vec2f(x, y + 40.0f), Colour(1.0f, 0.0f, 0.0f), Vec2f(x + 40.0f, y), Colour(0.0f, 1.0f, 0.0f), Vec2f(x + 80.0f, y + 40.0f), Colour(0.0f, 0.0f, 1.0f));

    // --- Misc ----------------------------------------------------------------

    x -= 15.0f;
    x += kStepX * 2;

    SetColour(dd, kColourRed);
    FillArrowHead(dd, Vec2f(x, y), Vec2f(1.0f, 1.0f), 15.0f);

    x += kStepX;
    FillArrow(dd, Vec2f(x, y), Vec2f(1.0f, -1.0f), 15.0f);

    x += kStepX;
    FillLineArrow(dd, Vec2f(x - 30.0f, y + 20.0f), Vec2f(x + 30.0f, y - 20.0f), 15.0f);

    x += kStepX;
    DrawAxes(dd, Vec2f(x, y), 30.0f);

    x += kStepX;
    SetColour(dd, kColourPurple);
    DrawGrid(dd, Vec2f(x, y), 4, 4, kStepX * 0.125f);

    // --- Text ----------------------------------------------------------------

    const float kTextStepX = 180.0f;
    float th = dd->TextHeight();

    x = 30.0f;
    y += kStepY;

    const float kTextAxes = 10.0f;

    SetColour(dd, kColourWhite);

    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawText(dd, x, y, "DrawText");

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawTextF(dd, x, y, "DrawTextF %d", 42);

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawText(dd, Vec2f(x, y), Vec2f(10.0f, -th), "DrawTextOffset");

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawTextF(dd, Vec2f(x, y), Vec2f(10.0f, -th), "DrawTextFOffset %d", 99);

    x = 30.0f;
    y += kStepY / 2;

    x += kTextStepX / 2;
    y += th / 2;

    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawTextCentred(dd, x, y, "DrawCentred(x,y)");

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawTextCentredF(dd, x, y, "DrawCentredF %d", 7);

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawTextCentred(dd, Vec2f(x, y), Vec2f(10.0f, -th), "DrawCentred(offset)");

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);
    DrawTextCentredF(dd, Vec2f(x, y), Vec2f(10.0f, -th), "DrawCentredF(offset) %d", 3);

    x = 30.0f;
    y += kStepY;

    DrawTextRect textRect({kColourGreen, 0.3f}, { kColourPurple, 1});
    textRect.mBorderColour = kColourBlack;
    textRect.mBorderPad = 6;
    textRect.mUseTransform = transformLabels;

    textRect.Print("DrawTextRect");
    textRect.SetColour(kColourOrange);
    textRect.Print("Hello in orange");

    x += kTextStepX;
    DrawAxes2(dd, { x, y }, kTextAxes);

    textRect.DrawText(dd, { x, y }, { -10, +10 });
    textRect.DrawText(dd, { x, y }, { +10, +10 });
    textRect.DrawText(dd, { x, y }, { -10, -10 });
    textRect.DrawText(dd, { x, y }, { +10, -10 });
}

void DD::TestDraw3D(Draw* dd, bool transformLabels)
{
    const float kStepX  = 4.0f;
    const float kStepY  = 4.0f;
    const float kSize   = 1.0f;
    const float kStartX = -18.0f;

    float x = kStartX;
    float y = 8.0f;

    dd->Push();

    SetGrey(dd, 0.5f);
    FillSquare(dd, { 0, 0, -0.1f }, 20.0f);

    // --- Lines -------------------------------------------------------------

    float lw = 0.5f;
    Vec3f up = vl_ny;

    SetColour(dd, kColourWhite);
    DrawLine(dd, x, y, 1.0f, x + 2.0f, y + 1.0f, 2.0f);

    x += kStepX;
    FillLine(dd, Vec3f(x, y, 1.0f), Vec3f(x + 2.0f, y + 1.0f, 2.0f), lw, up);

    x += kStepX;
    DrawLine(dd, Vec3f(x, y, 1.0f), Vec3f(x + 2.0f, y + 1.0f, 2.0f));

    x += kStepX;
    FillLine(dd, Vec3f(x, y, 1.0f), Vec3f(x + 2.0f, y + 1.0f, 2.0f), lw, up);

    x += kStepX;
    Vec3f lineStripPts[] =
    {
        Vec3f(x, y, 1.0f), Vec3f(x + 1.0f, y, 2.0f), Vec3f(x + 2.0f, y, 1.0f), Vec3f(x + 3.0f, y, 2.0f)
    };
    DrawLineStrip(dd, HL_SIZE(lineStripPts), lineStripPts);

    x += kStepX;
    Vec3f fillStripPts[] =
    {
        Vec3f(x, y, 1.0f), Vec3f(x + 1.0f, y, 2.0f), Vec3f(x + 2.0f, y, 1.0f), Vec3f(x + 3.0f, y, 2.0f)
    };
    FillLineStrip(dd, HL_SIZE(fillStripPts), fillStripPts, lw, up);

    x += kStepX;
    Vec3f lineLoopPts[] =
    {
        Vec3f(x, y, 1.0f), Vec3f(x + 2.0f, y, 1.0f), Vec3f(x + 2.0f, y, 3.0f), Vec3f(x, y, 3.0f)
    };
    DrawLineLoop(dd, HL_SIZE(lineLoopPts), lineLoopPts);

    x += kStepX;
    Vec3f fillLoopPts[] = { Vec3f(x, y, 1.0f), Vec3f(x + 2.0f, y, 1.0f), Vec3f(x + 2.0f, y, 3.0f), Vec3f(x, y, 3.0f) };
    FillLineLoop(dd, HL_SIZE(fillLoopPts), fillLoopPts, lw, up);

    // --- Boxes / cubes -------------------------------------------------------

    x = kStartX;
    y -= kStepY;

    SetColour(dd, kColourGreen);
    DrawCube(dd, Vec3f(x, y, kSize), kSize);

    x += kStepX;
    FillCube(dd, Vec3f(x, y, kSize), kSize);

    x += kStepX;
    DrawBox(dd, Vec3f(x - kSize, y - kSize, 0.0f), Vec3f(x + kSize, y + kSize, 2.0f * kSize));

    x += kStepX;
    FillBox(dd, Vec3f(x - kSize, y - kSize, 0.0f), Vec3f(x + kSize, y + kSize, 2.0f * kSize));

    x += kStepX;
    Vec3f drawCorners3[8] =
    {
        Vec3f(x - kSize, y - kSize, 0.0f), Vec3f(x + kSize, y - kSize, 0.0f),
        Vec3f(x - kSize, y + kSize, 0.0f), Vec3f(x + kSize, y + kSize, 0.0f),
        Vec3f(x - kSize / 2, y - kSize, 2 * kSize), Vec3f(x + 3 * kSize / 2, y - kSize, 2 * kSize),
        Vec3f(x - kSize / 2, y + kSize, 2 * kSize), Vec3f(x + 3 * kSize / 2, y + kSize, 2 * kSize),
    };
    DrawBox(dd, drawCorners3);

    x += kStepX;
    Vec3f fillCorners3[8] =
    {
        Vec3f(x - kSize, y - kSize, 0.0f), Vec3f(x + kSize, y - kSize, 0.0f),
        Vec3f(x - kSize, y + kSize, 0.0f), Vec3f(x + kSize, y + kSize, 0.0f),
        Vec3f(x - kSize / 2, y - kSize, 2 * kSize), Vec3f(x + 3 * kSize / 2, y - kSize, 2 * kSize),
        Vec3f(x - kSize / 2, y + kSize, 2 * kSize), Vec3f(x + 3 * kSize / 2, y + kSize, 2 * kSize),
    };
    FillBox(dd, fillCorners3);

#ifdef HL_DEFS_H
    x += kStepX;
    Bounds3 drawBounds3(Vec3f(x - kSize, y - kSize, 0.0f), Vec3f(x + kSize, y + kSize, 2.0f * kSize));
    DrawBox(dd, drawBounds3);

    x += kStepX;
    Bounds3 fillBounds3(Vec3f(x - kSize, y - kSize, 0.0f), Vec3f(x + kSize, y + kSize, 2.0f * kSize));
    FillBox(dd, fillBounds3);

    x += kStepX;

    const float kOBAngle3D = 0.5f;

    Transform3 ob3Xform;
    ob3Xform.SetRot(vl_z, kOBAngle3D);
    ob3Xform.SetTrans(Vec3f(x, y, kSize));

    OrientedBox3 drawOB3(ob3Xform, Bounds3(Vec3f(-kSize), Vec3f(kSize)));
    DrawBox(dd, drawOB3);

    x += kStepX;
    ob3Xform.SetTrans(Vec3f(x, y, kSize));
    OrientedBox3 fillOB3(ob3Xform, Bounds3(Vec3f(-kSize), Vec3f(kSize)));
    FillBox(dd, fillOB3);
#endif

    // --- Squares / rects (3D) ------------------------------------------------

    x = kStartX;
    y -= kStepY;

    int label = 0;

    SetLabelColour(dd, label++);
    DrawSquare(dd, Vec3f(x, y, 0.0f), kSize);

    x += kStepX;
    SetLabelColour(dd, label++);
    FillSquare(dd, Vec3f(x, y, 0.0f), kSize);

    x += kStepX;
    SetLabelColour(dd, label++);
    DrawRect(dd, Vec3f(x, y, 0.0f), Vec2f(kSize, kSize * 0.5f));

    x += kStepX;
    SetLabelColour(dd, label++);
    FillRect(dd, Vec3f(x, y, 0.0f), Vec2f(kSize, kSize * 0.5f));

    x += kStepX;
    Vec3f drawRectCorners[4] = {
        Vec3f(x - kSize - 0.5, y - kSize, 0.0f), Vec3f(x + kSize - 0.5, y - kSize, 0.0f),
        Vec3f(x - kSize      , y + kSize, 0.0f), Vec3f(x + kSize      , y + kSize, 0.0f)
    };
    SetLabelColour(dd, label++);
    DrawRect(dd, drawRectCorners);

    x += kStepX;
    Vec3f fillRectCorners[4] =
    {
        Vec3f(x - kSize - 0.5, y - kSize, 0.0f), Vec3f(x + kSize - 0.5, y - kSize, 0.0f),
        Vec3f(x - kSize      , y + kSize, 0.0f), Vec3f(x + kSize      , y + kSize, 0.0f)
    };
    SetLabelColour(dd, label++);
    FillRect(dd, fillRectCorners);

    x += kStepX;
    DrawAxes(dd, { x, y, 0.0f }, kSize * 1.5f);

    x += kStepX;
    SetLabelColour(dd, label++);
    DrawGrid(dd, Vec3f(x, y, 0.0f), 5, 5, kSize * 0.5f);

    // --- Frustum ---------------------------------------------------------

    x += kStepX;
    Mat4f cameraToClip = HRPersp4f(30.0f, 30.0f, 0.3f, 3.0f);
    Mat4f clipToCamera = InvHPersp(cameraToClip);

    Mat4f clipToWorld = clipToCamera * HRRot4f(vl_x, vl_halfPi) * HRTrans4f(Vec3f(x, y - kStepY / 2, kSize));

    SetLabelColour(dd, label++);
    DrawFrustum(dd, clipToWorld);

    x += kStepX;
    clipToWorld = clipToCamera * HRRot4f(vl_x, vl_halfPi) * HRTrans4f(Vec3f(x, y - kStepY / 2, kSize));

    SetLabelColour(dd, label++);
    FillFrustum(dd, clipToWorld);

    // --- Triangles -----------------------------------------------------------

    x = kStartX;
    y -= kStepY;

    SetColour(dd, kColourYellow);
    DrawTriangle(dd, Vec3f(x, y, 0.0f), Vec3f(x + 2.0f, y, 0.0f), Vec3f(x + 1.0f, y, 2.0f));

    x += kStepX;
    FillTriangle(dd, Vec3f(x, y, 0.0f), Vec3f(x + 2.0f, y, 0.0f), Vec3f(x + 1.0f, y, 2.0f));

    x += kStepX;
    DrawTriangle(dd, Vec3f(x, y, 0.0f), Colour(1.0f, 0.0f, 0.0f), Vec3f(x + 2.0f, y, 0.0f), Colour(0.0f, 1.0f, 0.0f), Vec3f(x + 1.0f, y, 2.0f), Colour(0.0f, 0.0f, 1.0f));

    x += kStepX;
    FillTriangle(dd, Vec3f(x, y, 0.0f), Colour(1.0f, 0.0f, 0.0f), Vec3f(x + 2.0f, y, 0.0f), Colour(0.0f, 1.0f, 0.0f), Vec3f(x + 1.0f, y, 2.0f), Colour(0.0f, 0.0f, 1.0f));

    // --- Circles / spheres / cones / cylinders --------------------------------

    x += kStepX;
    SetColour(dd, kColourYellow);
    DrawCircle(dd, Vec3f(x, y, 0.0f), kSize);

    x += kStepX;
    FillCircle(dd, Vec3f(x, y, 0.0f), kSize);

    x += kStepX;
    DrawRing(dd, Vec3f(x, y, 0.0f), kSize, kSize * 0.2f);

    x += kStepX;
    FillRing(dd, Vec3f(x, y, 0.0f), kSize, kSize * 0.2f);

    x = kStartX;
    y -= kStepY;

    SetColour(dd, kColourOrange);
    DrawSphere(dd, Vec3f(x, y, kSize), kSize);

    x += kStepX;
    FillSphere(dd, Vec3f(x, y, kSize), kSize);

    x += kStepX;
    DrawCone(dd, Vec3f(x, y, 0.0f), vl_z, 2.0f * kSize, kSize);

    x += kStepX;
    FillCone(dd, Vec3f(x, y, 0.0f), vl_z, 2.0f * kSize, kSize);

    x += kStepX;
    DrawCylinder(dd, Vec3f(x, y, 0.0f), vl_z, 2.0f * kSize, kSize);

    x += kStepX;
    FillCylinder(dd, Vec3f(x, y, 0.0f), vl_z, 2.0f * kSize, kSize);

    x += kStepX;
    DrawCapsule(dd, Vec3f(x, y, 0.0f), vl_z, 2.0f * kSize, kSize * 0.7f);

    x += kStepX;
    FillCapsule(dd, Vec3f(x, y, 0.0f), vl_z, 2.0f * kSize, kSize * 0.7f);

    // --- Arrows ------------------------------------------------------------

    x += kStepX;
    SetColour(dd, kColourRed);
    FillArrowHead(dd, Vec3f(x, y, 0.0f), Vec3f(1.0f, 0.0f, 0.5f), kSize * 0.5f);

    x += kStepX;
    FillArrow(dd, Vec3f(x, y, 0.0f), Vec3f(1.0f, 0.0f, 1.0f), kSize * 0.5f);

    x += kStepX;
    FillLineArrow(dd, Vec3f(x - kSize, y, 0.0f), Vec3f(x + kSize, y, 2.0f * kSize), kSize * 0.5f);

    // --- Text ----------------------------------------------------------------

    x = kStartX;
    y -= kStepY;

    const float kTextAxes = 0.3f;
    float th = dd->TextHeight();
    float z = 0.3f;

    SetColour(dd, kColourWhite);

    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    DrawText(dd, Vec3f(x, y, z), vl_0, "DrawText");

    x += kStepX;
    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    DrawTextF(dd, Vec3f(x, y, z), vl_0, "DrawTextF %d", 3);

    x += kStepX;
    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    DrawTextCentred(dd, Vec3f(x, y, z), vl_0, "DrawCentred");

    x += kStepX;
    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    DrawTextCentredF(dd, Vec3f(x, y, z), vl_0, "DrawCentredF %d", 9);

    x += kStepX;
    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    DrawText(dd, Vec3f(x, y, z), { 20, -th }, "DrawTextOffset");

    x += kStepX;
    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    DrawTextCentred(dd, Vec3f(x, y, z), { 20, -th * 2 }, "DrawCentredOffset");

    DrawTextRect textRect;
    textRect.mRectColour.a = 0.5f;
    textRect.mBorderColour = kColourYellow;
    textRect.mBorderPad = 6;
    textRect.mUseTransform = transformLabels;

    textRect.Print("DrawTextRect");
    textRect.SetColour(kColourRed);
    textRect.Print("Hello in red");

    x += kStepX * 2;
    DrawAxes3(dd, Vec3f(x, y, z), kTextAxes);
    textRect.DrawText(dd, Vec3f(x, y, z), {+10, +10});
    textRect.DrawText(dd, Vec3f(x, y, z), {-10, +10});
    textRect.DrawText(dd, Vec3f(x, y, z), {+10, -10});
    textRect.DrawText(dd, Vec3f(x, y, z), {-10, -10});

    dd->Pop();
}
