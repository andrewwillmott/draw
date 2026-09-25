#include "TestDraw.hpp"

using namespace DD;

int main(int argc, const char* argv[])
{
    Draw draw;

    Vec2f ss(1024, 768);

    draw.SetScreenSize(ss);
    SetGrey(&draw, 0.4f);
    FillRect(&draw, Vec2f(0.0f), ss);

    TestDraw2D(&draw);

    FILE* svg = fopen("draw2D.svg", "w");
    if (!svg)
        return 1;

    RenderSVG(&draw, svg);
    fclose(svg);

    draw.Clear();

    // hack together camera...
    Mat4f cameraToWorld = HRTrans4f({0, 0, 40}) * HRRot4f(vl_x, vl_quarterPi);

    float aspect = ss.x / ss.y;
    Mat4f cameraToClip = HRPersp4f(45.0f * aspect, 45.0f, 1.0f, 300.0f);

    Mat4f worldToClip = InvHRRigid(cameraToWorld) * cameraToClip;

    draw.SetWorldToClip(worldToClip);

    TestDraw3D(&draw);

    svg = fopen("draw3D.svg", "w");
    if (!svg)
        return 1;

    RenderSVG(&draw, svg);
    fclose(svg);

    return 0;
}