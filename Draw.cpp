//
// Draw.cpp
//
// Simple 2D/3D drawing API intended for development/debug use
//
// Andrew Willmott
//

#include "Draw.hpp"

using namespace DD;

// -----------------------------------------------------------------------------
// MARK: - 2D primitives -

namespace
{
    const int kMaxTess = 5;  // max tesselation of e.g. curved surfaces

    const int kSubdivisions = 1 << kMaxTess;
    Vec2f sCircleVertices[kSubdivisions + 1];

    struct CircleInit
    {
        CircleInit()
        {
            float delta = vlf_pi / kSubdivisions;

            for (int i = 0; i < kSubdivisions; i++)
                sCircleVertices[i] = Vec2f(sinf(i * delta), -cosf(i * delta));

            sCircleVertices[kSubdivisions] = -sCircleVertices[0];
        }
    } sCircleInit;

    Mat4f RadialTransform(Vec3f origin, Vec3f up, float radius)
    {
        Mat4f result(RRot3f(vl_z, up) * radius);
        result.w.xyz = origin;
        return result;
    }

    Mat4f SphereTransform(Vec3f origin, float radius)
    {
        Mat4f result(Vec4f(radius, radius, radius, 1.0f));
        result.w.xyz = origin;
        return result;
    }

    constexpr float kCornerBreak = 0.707107f;  // at what point to stop mitre-ing and break lines
}

void DD::DrawLine(Draw* dd, Vec2f from, Vec2f to)
{
    const Vec2f lines[] = { from, to };

    dd->DrawLines(HL_SIZE(lines), lines);
}

void DD::FillLine(Draw* dd, Vec2f from, Vec2f to, float w)
{
    float unitPixels2 = vl_min(sqrlen(dd->Transform2D().x), sqrlen(dd->Transform2D().y));

    if (sqrlen(w) * unitPixels2 <= 1.0f)
    {
        const Vec2f lines[] = { from, to };
        return dd->DrawLines(HL_SIZE(lines), lines);
    }

    Vec2f dx = to - from;
    Vec2f dy = cross(dx);

    dy *= 0.5f * w / len(dy);

    const Vec2f v[] =
    {
        from - dy, from - dy + dx,
        from + dy, from + dy + dx,
    };

    FillRect(dd, v);
}

void DD::DrawLineStrip(Draw* dd, int count, const Vec2f coords[])
{
    dd->DrawLineStrip(count, coords);
}

void DD::FillLineStrip(Draw* dd, int count, const Vec2f coords[], float w)
{
    // min unit square side in pixels
    float unitPixels2 = vl_min(sqrlen(dd->Transform2D().x), sqrlen(dd->Transform2D().y));

    if (sqr(w) * unitPixels2 <= 1.0f)
        return dd->DrawLineStrip(count, coords);

    w *= 0.5f;

    if (count <= 1)
    {
        if (count == 1)
            FillSquare(dd, coords[0], w);
        return;
    }

    Vec2f p0 = coords[0];
    Vec2f t0 = norm_safe(coords[1] - coords[0]) * w;
    Vec2f n0 = cross(t0);
    Vec2f mp0 = n0, mn0 = -n0, mp1, mn1;

    p0 -= t0;  // start cap

    for (int i = 1; i < count - 1; i++)
    {
        Vec2f p1 = coords[i];
        Vec2f t1 = norm_safe(coords[i + 1] - p1) * w;
        Vec2f n1 = cross(t1);

        mp1 = norm_safe(n0 + n1);  // halfway vector
        float scale = dot(mp1, n1);

        if (scale >= kCornerBreak * w)
        {
            mp1 *= w * w / scale;
            mn1 = -mp1;

            const Vec2f corners[4] =
            {
                p0 + mp0, p0 + mn0,
                p1 + mp1, p1 + mn1,
            };

            FillRect(dd, corners);
        }
        else
        {
            // split the corner to avoid long mitres
            bool left = dot(t0, n1) < 0.0f;

            mp1 = n0;  // finish aligned to previous segment
            mn1 = -mp1;

            // push out end cap
            if (left)
            {
                mn1 += t0;
                mp1 -= t0;
            }
            else
            {
                mn1 -= t0;
                mp1 += t0;
            }

            const Vec2f corners[4] =
            {
                p0 + mp0, p0 + mn0,
                p1 + mp1, p1 + mn1,
            };

            FillRect(dd, corners);

            // fill gap at corner
            Vec2f verts[3] = { p1, p1, p1 };

            if (left)
            {
                verts[1] -= (n0 - t0);
                verts[2] -= (n1 + t1);
            }
            else
            {
                verts[2] += (n0 + t0);
                verts[1] += (n1 - t1);
            }

            dd->DrawTriangles(3, verts);

            mp1 = n1;  // continue aligned to next segment
            mn1 = -mp1;

            // push out start cap
            if (left)
            {
                mn1 -= t1;
                mp1 += t1;
            }
            else
            {
                mn1 += t1;
                mp1 -= t1;
            }
        }

        p0 = p1;
        t0 = t1;
        n0 = n1;

        mp0 = mp1;
        mn0 = mn1;
    }

    Vec2f p1 = coords[count - 1];
    mp1 = n0;
    mn1 = -n0;

    p1 += t0;  // end cap

    const Vec2f corners[4] =
    {
        p0 + mp0, p0 + mn0,
        p1 + mp1, p1 + mn1,
    };

    FillRect(dd, corners);
}

void DD::DrawLineLoop(Draw* dd, int count, const Vec2f coords[])
{
    dd->DrawLineStrip(count, coords);
    if (count >= 2)
        DrawLine(dd, coords[count - 1], coords[0]);
}

void DD::FillLineLoop(Draw* dd, int count, const Vec2f coords[], float w)
{
    // min unit square side in pixels
    float unitPixels2 = vl_min(sqrlen(dd->Transform2D().x), sqrlen(dd->Transform2D().y));

    if (sqr(w) * unitPixels2 <= 1.0f)
        return DrawLineLoop(dd, count, coords);

    if (count <= 2)
    {
        if (count == 2)
            FillLine(dd, coords[0], coords[1], w);
        else if (count == 1)
            FillSquare(dd, coords[0], w * 0.5f);
        return;
    }

    w *= 0.5f;

    Vec2f p0 = coords[count - 1];
    Vec2f t0 = norm_safe(coords[0] - p0) * w;
    Vec2f n0 = cross(t0);
    Vec2f mp0, mn0, mp1, mn1;

    int ic = 0;

    for (int i = 0; i <= count; i++)
    {
        Vec2f p1 = coords[ic];
        if (++ic == count)
            ic = 0;
        Vec2f t1 = norm_safe(coords[ic] - p1) * w;
        Vec2f n1 = cross(t1);

        mp1 = norm_safe(n0 + n1);  // halfway vector

        float scale = dot(mp1, n1);

        if (scale >= kCornerBreak * w)
        {
            mp1 *= w * w / scale;
            mn1 = -mp1;

            if (i > 0)
            {
                const Vec2f corners[4] =
                {
                    p0 + mp0, p0 + mn0,
                    p1 + mp1, p1 + mn1,
                };

                FillRect(dd, corners);
            }
        }
        else
        {
            // split the corner to avoid long mitres
            bool left = dot(t0, n1) < 0.0f;

            if (i > 0)
            {
                mp1 = n0;  // finish aligned to previous segment
                mn1 = -mp1;

                // push out end cap
                if (left)
                {
                    mn1 += t0;
                    mp1 -= t0;
                }
                else
                {
                    mn1 -= t0;
                    mp1 += t0;
                }

                const Vec2f corners[4] =
                {
                    p0 + mp0, p0 + mn0,
                    p1 + mp1, p1 + mn1,
                };

                FillRect(dd, corners);

                // fill gap at corner
                Vec2f verts[3] = { p1, p1, p1 };

                if (left)
                {
                    verts[1] -= (n0 - t0);
                    verts[2] -= (n1 + t1);
                }
                else
                {
                    verts[2] += (n0 + t0);
                    verts[1] += (n1 - t1);
                }

                dd->DrawTriangles(3, verts);
            }

            mp1 = n1;  // continue aligned to next segment
            mn1 = -mp1;

            // push out start cap
            if (left)
            {
                mn1 -= t1;
                mp1 += t1;
            }
            else
            {
                mn1 += t1;
                mp1 -= t1;
            }
        }

        p0 = p1;
        t0 = t1;
        n0 = n1;

        mp0 = mp1;
        mn0 = mn1;
    }
}

void DD::DrawRect(Draw* dd, Vec2f min, Vec2f max)
{
    const Vec2f v[] =
    {
             min,       { max.x, min.y },
      { min.x, max.y },      max,
    };

    DrawRect(dd, v);
}

void DD::FillRect(Draw* dd, Vec2f min, Vec2f max)
{
    const Vec2f v[] =
    {
             min,       { max.x, min.y },
      { min.x, max.y },      max,
    };

    FillRect(dd, v);
}

void DD::DrawRect(Draw* dd, const Vec2f c[4])
{
    const Vec2f lines[] =
    {
        c[0], c[1],
        c[2], c[3],
        c[0], c[2],
        c[1], c[3]
    };

    dd->DrawLines(HL_SIZE(lines), lines);
}

void DD::FillRect(Draw* dd, const Vec2f c[4])
{
    const Vec2f tris[] =
    {
        c[0], c[1], c[2],
        c[2], c[1], c[3]
    };

    dd->DrawTriangles(HL_SIZE(tris), tris);
}

void DD::DrawTriangle(Draw* draw, Vec2f p0, Vec2f p1, Vec2f p2)
{
    const Vec2f points[] = { p0, p1, p2, p0 };
    draw->DrawLineStrip(4, points);
}

void DD::FillTriangle(Draw* draw, Vec2f p0, Vec2f p1, Vec2f p2)
{
    const Vec2f points[] = { p0, p1, p2 };
    draw->DrawTriangles(3, points);
}

void DD::DrawTriangle(Draw* draw, Vec2f p0, Colour c0, Vec2f p1, Colour c1, Vec2f p2, Colour c2)
{
    const Vec2f points[] = { p0, p1, p2, p0 };
    const ColourAlpha colours[] = { { c0, 1 }, { c1, 1 }, { c2, 1 }, { c0, 1 } };

    draw->DrawLineStrip(4, points, colours);
}

void DD::FillTriangle(Draw* draw, Vec2f p0, Colour c0, Vec2f p1, Colour c1, Vec2f p2, Colour c2)
{
    const Vec2f points[] = { p0, p1, p2 };
    const ColourAlpha colours[] = { { c0, 1 }, { c1, 1 }, { c2, 1 } };

    draw->DrawTriangles(3, points, colours);
}

void DD::DrawCircle(Draw* dd, Vec2f o, float r)
{
    int s = 1 << dd->FindLOD2(r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec2f lines[kSubdivisions * 4];
    Vec2f* v = lines;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        (*v++) = o + r * cv[  i  ];
        (*v++) = o + r * cv[i + s];

        (*v++) = o - r * cv[  i  ];
        (*v++) = o - r * cv[i + s];
    }

    dd->DrawLines(v - lines, lines);
}

void DD::FillCircle(Draw* dd, Vec2f o, float r)
{
    int s = 1 << dd->FindLOD2(r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec2f tris[kSubdivisions * 6];
    Vec2f* v = tris;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        (*v++) = o + r * cv[  i  ];
        (*v++) = o + r * cv[i + s];
        (*v++) = o;

        (*v++) = o - r * cv[  i  ];
        (*v++) = o - r * cv[i + s];
        (*v++) = o;
    }

    dd->DrawTriangles(v - tris, tris);
}

void DD::DrawRing(Draw* dd, Vec2f o, float r, float w)
{
    int s = 1 << dd->FindLOD2(r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    w *= 0.5f;
    float r0 = r - w;
    float r1 = r + w;

    Vec2f lines[kSubdivisions * 8];
    Vec2f* v = lines;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        Vec2f c0 = cv[  i  ];
        Vec2f c1 = cv[i + s];

        (*v++) = o + r0 * c0;
        (*v++) = o + r0 * c1;
        (*v++) = o + r1 * c0;
        (*v++) = o + r1 * c1;

        (*v++) = o - r0 * c0;
        (*v++) = o - r0 * c1;
        (*v++) = o - r1 * c0;
        (*v++) = o - r1 * c1;
    }

    dd->DrawLines(v - lines, lines);
}

void DD::FillRing(Draw* dd, Vec2f o, float r, float w)
{
    int s = 1 << dd->FindLOD2(r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    w *= 0.5f;
    float r0 = r - w;
    float r1 = r + w;

    Vec2f tris[kSubdivisions * 12];
    Vec2f* v = tris;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        Vec2f c0 = cv[  i  ];
        Vec2f c1 = cv[i + s];

        (*v++) = o + r0 * c0;
        (*v++) = o + r1 * c0;
        (*v++) = o + r0 * c1;

        (*v++) = o + r1 * c1;
        (*v++) = o + r0 * c1;
        (*v++) = o + r1 * c0;

        (*v++) = o - r0 * c0;
        (*v++) = o - r1 * c0;
        (*v++) = o - r0 * c1;

        (*v++) = o - r1 * c1;
        (*v++) = o - r0 * c1;
        (*v++) = o - r1 * c0;
    }

    dd->DrawTriangles(v - tris, tris);
}

void DD::DrawAxes(Draw* dd, Vec2f origin, float size)
{
    dd->PushRenderState();
    dd->SetColour(kColourRed);
    DrawLine(dd, origin, origin + Vec2f(size, 0.0f));
    dd->SetColour(kColourGreen);
    DrawLine(dd, origin, origin + Vec2f(0.0f, size));
    dd->PopRenderState();
}

void DD::DrawGrid(Draw* dd, Vec2f p, int nx, int ny, float cw)
{
    float x0 = p.x - 0.5f * nx * cw;
    float x1 = p.x + 0.5f * nx * cw;
    float y0 = p.y - 0.5f * ny * cw;
    float y1 = p.y + 0.5f * ny * cw;

    for (int i = 0; i <= ny; i++)
        DrawLine(dd, x0, y0 + i * cw, x1, y0 + i * cw);

    for (int i = 0; i <= nx; i++)
        DrawLine(dd, x0 + i * cw, y0, x0 + i * cw, y1);
}

void DD::FillArrowHead(Draw* dd, Vec2f p, Vec2f d, float size, float ss)
{
    d = norm_safe(d);
    Vec2f u = cross(d);

    Vec2f triangle[] =
    {
        p + u * size,
        p - u * size,
        p + d * size * ss
    };

    dd->DrawTriangles(HL_SIZE(triangle), triangle);
}

void DD::FillArrow(Draw* dd, Vec2f p, Vec2f d, float size, Vec3f ss)
{
    d = norm_safe(d);
    Vec2f u = cross(d);

    ss *= size;

    Vec2f quad[] =
    {
        p + u * ss.x - d * ss.y,
        p - u * ss.x - d * ss.y,
        p + u * ss.x,
        p - u * ss.x
    };

    FillRect(dd, quad);

    Vec2f triangle[] =
    {
        p + u * size,
        p - u * size,
        p + d * ss.z
    };

    dd->DrawTriangles(HL_SIZE(triangle), triangle);
}

void DD::FillLineArrow(Draw* dd, Vec2f v0, Vec2f v1, float size, Vec3f ss)
{
    Vec2f d = v1 - v0;
    float r = len(d);
    Vec2f n = d / (r + 1e-6f);
    Vec2f u = cross(n);

    ss *= size;

    if (r <= 1e-6f)
    {
        FillCircle(dd, v0, ss.x);
        return;
    }
    else if (r <= ss.z)
    {
        v0 += 0.5f * (d - n * ss.z);
        v1 = v0 + n * ss.z;
    }
    else
    {
        Vec2f vm = v1 - n * ss.z;

        Vec2f quad[] =
        {
            v0 + u * ss.x,
            v0 - u * ss.x,
            vm + u * ss.x,
            vm - u * ss.x
        };

        FillRect(dd, quad);

        v0 = vm;
    }

    Vec2f triangle[] =
    {
        v0 + u * ss.y,
        v0 - u * ss.y,
        v1
    };

    dd->DrawTriangles(HL_SIZE(triangle), triangle);
}

void DD::PushPlotTransform(Draw* dd, float pad, float s, Vec2f o)
{
    Vec2f ss = dd->ScreenSize() - abs(o);
    float ms = ss.x <= ss.y ? ss.x : ss.y;

    float size   = 0.5f * ms - pad;
    Vec2f offset = 0.5f * (dd->ScreenSize() + o);

    PushTransform(dd, HScale3f(Vec2f(size, -size) / s) * HRTrans3f(offset));
}

void DD::PushPlotTransformUnit(Draw* dd, float pad, float s, Vec2f o)
{
    Vec2f ss = dd->ScreenSize() - abs(o);
    float ms = ss.x <= ss.y ? ss.x : ss.y;

    float size   = 0.5f * ms - pad;
    Vec2f offset = 0.5f * (dd->ScreenSize() + o);

    PushTransform(dd, HScale3f(Vec2f{2.0f}) * HRTrans3f({-s, -s}) * HScale3f(Vec2f(size, -size) / s) * HRTrans3f(offset));
}

// -----------------------------------------------------------------------------
// MARK: - 3D primitives -

void DD::DrawLine(Draw* dd, Vec3f from, Vec3f to)
{
    const Vec3f lines[2] = { from, to };
    dd->DrawLines(HL_SIZE(lines), lines);
}

void DD::FillLine(Draw* dd, Vec3f from, Vec3f to, float w, Vec3f up)
{
    Vec3f dx = to - from;
    Vec3f dy = norm_safe(cross(up, dx));

    dy *= 0.5f * w / len(dy);

    Vec3f v[] =
    {
        from - dy, from - dy + dx,
        from + dy, from + dy + dx,
    };

    FillRect(dd, v);
}

void DD::DrawLineStrip(Draw* dd, int count, const Vec3f coords[])
{
    dd->DrawLineStrip(count, coords);
}

void DD::FillLineStrip(Draw* dd, int count, const Vec3f coords[], float w, Vec3f up)
{
    w *= 0.5f;

    if (count <= 1)
    {
        if (count == 1)
            FillSquare(dd, coords[0], w);
        return;
    }

    Vec3f p0 = coords[0];
    Vec3f t0 = norm_safe(coords[1] - coords[0]) * w;
    Vec3f n0 = norm_safe(cross(t0, up)) * w;
    Vec3f mp0 = n0, mn0 = -n0, mp1, mn1;

    p0 -= t0;  // start cap

    for (int i = 1; i < count - 1; i++)
    {
        Vec3f p1 = coords[i];
        Vec3f t1 = norm_safe(coords[i + 1] - p1) * w;
        Vec3f n1 = norm_safe(cross(t1, up)) * w;

        mp1 = norm_safe(n0 + n1);  // halfway vector

        float scale = dot(mp1, n1);

        if (scale >= kCornerBreak * w)
        {
            mp1 *= w * w / scale;
            mn1 = -mp1;

            const Vec3f corners[4] =
            {
                p0 + mn0, p0 + mp0,
                p1 + mn1, p1 + mp1,
            };

            FillRect(dd, corners);
        }
        else
        {
            // split the corner to avoid long mitres
            bool left = dot(t0, n1) < 0.0f;

            mp1 = n0;  // finish aligned to previous segment
            mn1 = -mp1;

            // push out end cap
            if (left)
            {
                mn1 += t0;
                mp1 -= t0;
            }
            else
            {
                mn1 -= t0;
                mp1 += t0;
            }

            const Vec3f corners[4] =
            {
                p0 + mn0, p0 + mp0,
                p1 + mn1, p1 + mp1,
            };

            FillRect(dd, corners);

            // fill gap at corner
            Vec3f verts[3] = { p1, p1, p1 };

            if (left)
            {
                verts[1] -= (n0 - t0);
                verts[2] -= (n1 + t1);
            }
            else
            {
                verts[2] += (n0 + t0);
                verts[1] += (n1 - t1);
            }

            dd->DrawTriangles(3, verts);

            mp1 = n1;  // continue aligned to next segment
            mn1 = -mp1;

            // push out start cap
            if (left)
            {
                mn1 -= t1;
                mp1 += t1;
            }
            else
            {
                mn1 += t1;
                mp1 -= t1;
            }
        }

        p0 = p1;
        t0 = t1;
        n0 = n1;

        mp0 = mp1;
        mn0 = mn1;
    }

    Vec3f p1 = coords[count - 1];
    mp1 = n0;
    mn1 = -n0;

    p1 += t0;  // end cap

    const Vec3f corners[4] =
    {
        p0 + mn0, p0 + mp0,
        p1 + mn1, p1 + mp1,
    };

    FillRect(dd, corners);
}

void DD::DrawLineLoop(Draw* dd, int count, const Vec3f coords[])
{
    dd->DrawLineStrip(count, coords);
    if (count >= 2)
        DrawLine(dd, coords[count - 1], coords[0]);
}

void DD::FillLineLoop(Draw* dd, int count, const Vec3f coords[], float w, Vec3f up)
{
    if (count <= 2)
    {
        if (count == 2)
            FillLine(dd, coords[0], coords[1], w);
        else if (count == 1)
            FillSquare(dd, coords[0], w * 0.5f);
        return;
    }

    w *= 0.5f;

    Vec3f p0 = coords[count - 1];
    Vec3f t0 = norm_safe(coords[0] - p0) * w;
    Vec3f n0 = norm_safe(cross(t0, up)) * w;
#if defined(__GNUC__)
    Vec3f mp0 = vl_0, mn0 = vl_0, mp1, mn1;  // warns despite i > 0 below
#else
    Vec3f mp0, mn0, mp1, mn1;
#endif

    int ic = 0;

    for (int i = 0; i <= count; i++)
    {
        Vec3f p1 = coords[ic];
        if (++ic == count)
            ic = 0;
        Vec3f t1 = norm_safe(coords[ic] - p1) * w;
        Vec3f n1 = norm_safe(cross(t1, up)) * w;

        mp1 = norm_safe(n0 + n1);  // halfway vector

        float scale = dot(mp1, n1);

        if (scale >= kCornerBreak * w)
        {
            mp1 *= w * w / scale;
            mn1 = -mp1;

            if (i > 0)
            {
                const Vec3f corners[4] =
                {
                    p0 + mn0, p0 + mp0,
                    p1 + mn1, p1 + mp1,
                };

                FillRect(dd, corners);
            }
        }
        else
        {
            // split the corner to avoid long mitres
            bool left = dot(t0, n1) < 0.0f;

            if (i > 0)
            {
                mp1 = n0;  // finish aligned to previous segment
                mn1 = -mp1;

                // push out end cap
                if (left)
                {
                    mn1 += t0;
                    mp1 -= t0;
                }
                else
                {
                    mn1 -= t0;
                    mp1 += t0;
                }

                const Vec3f corners[4] =
                {
                    p0 + mn0, p0 + mp0,
                    p1 + mn1, p1 + mp1,
                };

                FillRect(dd, corners);

                // fill gap at corner
                Vec3f verts[3] = { p1, p1, p1 };

                if (left)
                {
                    verts[1] -= (n0 - t0);
                    verts[2] -= (n1 + t1);
                }
                else
                {
                    verts[2] += (n0 + t0);
                    verts[1] += (n1 - t1);
                }

                dd->DrawTriangles(3, verts);
            }

            mp1 = n1;  // continue aligned to next segment
            mn1 = -mp1;

            // push out start cap
            if (left)
            {
                mn1 -= t1;
                mp1 += t1;
            }
            else
            {
                mn1 += t1;
                mp1 -= t1;
            }
        }

        p0 = p1;
        t0 = t1;
        n0 = n1;

        mp0 = mp1;
        mn0 = mn1;
    }
}

void DD::DrawBox(Draw* dd, Vec3f min, Vec3f max)
{
    const Vec3f c[] =
    {
                 min,            { max.x, min.y, min.z },
        { min.x, max.y, min.z }, { max.x, max.y, min.z },
        { min.x, min.y, max.z }, { max.x, min.y, max.z },
        { min.x, max.y, max.z },          max
    };

    DrawBox(dd, c);
}

void DD::FillBox(Draw* dd, Vec3f min, Vec3f max)
{
    const Vec3f c[] =
    {
                 min,            { max.x, min.y, min.z },
        { min.x, max.y, min.z }, { max.x, max.y, min.z },
        { min.x, min.y, max.z }, { max.x, min.y, max.z },
        { min.x, max.y, max.z },          max
    };

    FillBox(dd, c);
}

void DD::DrawBox(Draw* dd, const Vec3f c[8])
{
    const Vec3f lines[] =
    {
        c[0], c[1],
        c[2], c[3],
        c[4], c[5],
        c[6], c[7],

        c[0], c[4],
        c[1], c[5],
        c[2], c[6],
        c[3], c[7],

        c[0], c[2],
        c[1], c[3],
        c[4], c[6],
        c[5], c[7],
    };

    dd->DrawLines(HL_SIZE(lines), lines);
}

void DD::FillBox(Draw* dd, const Vec3f c[8])
{
    Vec3f tris[6 * 6] =
    {
        c[0], c[2], c[1],
        c[1], c[2], c[3],

        c[5], c[1], c[7],
        c[1], c[3], c[7],

        c[4], c[5], c[7],
        c[7], c[6], c[4],

        c[0], c[6], c[2],
        c[4], c[6], c[0],

        c[6], c[7], c[2],
        c[7], c[3], c[2],

        c[0], c[5], c[4],
        c[0], c[1], c[5],
    };

    dd->DrawTriangles(HL_SIZE(tris), tris);
}

void DD::DrawAxes(Draw* dd, Vec3f origin, float size)
{
    dd->PushRenderState();
    dd->SetColour(kColourRed);
    DrawLine(dd, origin, origin + Vec3f(size, 0.0f, 0.0f));
    dd->SetColour(kColourGreen);
    DrawLine(dd, origin, origin + Vec3f(0.0f, size, 0.0f));
    dd->SetColour(kColourBlue);
    DrawLine(dd, origin, origin + Vec3f(0.0f, 0.0f, size));
    dd->PopRenderState();
}

void DD::DrawGrid(Draw* dd, Vec3f p, int nx, int ny, float cw)
{
    float x0 = p.x - 0.5f * nx * cw;
    float x1 = p.x + 0.5f * nx * cw;
    float y0 = p.y - 0.5f * ny * cw;
    float y1 = p.y + 0.5f * ny * cw;

    for (int i = 0; i <= ny; i++)
        DrawLine(dd, x0, y0 + i * cw, p.z, x1, y0 + i * cw, p.z);

    for (int i = 0; i <= nx; i++)
        DrawLine(dd, x0 + i * cw, y0, p.z, x0 + i * cw, y1, p.z);
}

namespace
{
    void FindCorners(const Mat4f& clipToWorld, Vec2f depthRange, float zSign, Vec3f c[8])
    {
        Vec4f hc[8];
        int np = zSign < 0 ? 4 : 0;
        int fp = np ^ 4;

        hc[0 + np] = -clipToWorld[0] - clipToWorld[1] + clipToWorld[3];  // -1, -1, 0|-1, 1
        hc[1 + np] =  clipToWorld[0] - clipToWorld[1] + clipToWorld[3];
        hc[2 + np] = -clipToWorld[0] + clipToWorld[1] + clipToWorld[3];
        hc[3 + np] =  clipToWorld[0] + clipToWorld[1] + clipToWorld[3];

        if (depthRange.x != 0.0f)
            for (int i = 0; i < 4; i++)
                hc[i + np] += depthRange.x * clipToWorld[2];

        float zd = depthRange.y - depthRange.x;

        for (int i = 0; i < 4; i++)
            hc[i + fp] = hc[i + np] + zd * clipToWorld[2];

        for (int i = 0; i < 8; i++)
            c[i] = proj(hc[i]);
    }
}

void DD::DrawFrustum(Draw* dd, const Mat4f& clipToWorld, Vec2f depthRange, float zSign)
{
    Vec3f c[8];
    ::FindCorners(clipToWorld, depthRange, zSign, c);
    DrawBox(dd, c);
}

void DD::FillFrustum(Draw* dd, const Mat4f& clipToWorld, Vec2f depthRange, float zSign)
{
    Vec3f c[8];
    ::FindCorners(clipToWorld, depthRange, zSign, c);
    FillBox(dd, c);
}

void DD::DrawRect(Draw* dd, Vec3f p, Vec2f s)
{
    const Vec3f corners[] =
    {
        Vec3f(p.x - s.x, p.y - s.y, p.z),
        Vec3f(p.x + s.x, p.y - s.y, p.z),
        Vec3f(p.x - s.x, p.y + s.y, p.z),
        Vec3f(p.x + s.x, p.y + s.y, p.z),
    };

    DrawRect(dd, corners);
}

void DD::FillRect(Draw* dd, Vec3f p, Vec2f s)
{
    const Vec3f corners[] =
    {
        Vec3f(p.x - s.x, p.y - s.y, p.z),
        Vec3f(p.x + s.x, p.y - s.y, p.z),
        Vec3f(p.x - s.x, p.y + s.y, p.z),
        Vec3f(p.x + s.x, p.y + s.y, p.z),
    };

    FillRect(dd, corners);
}

void DD::DrawRect(Draw* dd, const Vec3f c[4])
{
    const Vec3f lines[] =
    {
        c[0], c[1],
        c[2], c[3],
        c[0], c[2],
        c[1], c[3]
    };

    dd->DrawLines(HL_SIZE(lines), lines);
}

void DD::FillRect(Draw* dd, const Vec3f c[4])
{
    const Vec3f tris[] =
    {
        c[0], c[1], c[2],
        c[2], c[1], c[3]
    };

    dd->DrawTriangles(HL_SIZE(tris), tris);
}

void DD::DrawTriangle(Draw* draw, Vec3f p0, Vec3f p1, Vec3f p2)
{
    const Vec3f points[] = { p0, p1, p2, p0 };
    draw->DrawLineStrip(4, points);
}

void DD::FillTriangle(Draw* draw, Vec3f p0, Vec3f p1, Vec3f p2)
{
    const Vec3f points[] = { p0, p1, p2 };
    draw->DrawTriangles(3, points);
}

void DD::DrawTriangle(Draw* draw, Vec3f p0, Colour c0, Vec3f p1, Colour c1, Vec3f p2, Colour c2)
{
    const Vec3f points[] = { p0, p1, p2, p0 };
    const ColourAlpha colours[] = { { c0, 1 }, { c1, 1 }, { c2, 1 }, { c0, 1 } };

    draw->DrawLineStrip(4, points, colours);
}

void DD::FillTriangle(Draw* draw, Vec3f p0, Colour c0, Vec3f p1, Colour c1, Vec3f p2, Colour c2)
{
    const Vec3f points[] = { p0, p1, p2 };
    const ColourAlpha colours[] = { { c0, 1 }, { c1, 1 }, { c2, 1 } };

    draw->DrawTriangles(3, points, colours);
}

void DD::DrawCircle(Draw* dd, Vec3f origin, float r, Vec3f up)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec3f lines[kSubdivisions * 4];
    Vec3f* v = lines;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        (*v++) = {  cv[  i  ], 0 };
        (*v++) = {  cv[i + s], 0 };
        (*v++) = { -cv[  i  ], 0 };
        (*v++) = { -cv[i + s], 0 };
    }

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));
    dd->DrawLines(v - lines, lines);
    dd->PopTransform3D();
}

void DD::FillCircle(Draw* dd, Vec3f origin, float r, Vec3f up)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec3f tris[kSubdivisions * 6];
    Vec3f* v = tris;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        (*v++) = vl_zero;
        (*v++) = { cv[  i  ], 0 };
        (*v++) = { cv[i + s], 0 };

        (*v++) = vl_zero;
        (*v++) = { -cv[  i  ], 0 };
        (*v++) = { -cv[i + s], 0 };
    }

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));
    dd->DrawTriangles(v - tris, tris);
    dd->PopTransform3D();
}

void DD::DrawRing(Draw* dd, Vec3f o, float r, float w, Vec3f up)
{
    int s = 1 << dd->FindLOD3(o, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec3f lines[kSubdivisions * 12];
    Vec3f* v = lines;

    w *= 0.5f;
    float r0 = r - w;
    float r1 = r + w;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        Vec2f c0 = cv[  i  ];
        Vec2f c1 = cv[i + s];

        (*v++) = { c0 * +r0, 0 };
        (*v++) = { c1 * +r0, 0 };
        (*v++) = { c0 * +r1, 0 };
        (*v++) = { c1 * +r1, 0 };

        (*v++) = { c0 * -r0, 0 };
        (*v++) = { c1 * -r0, 0 };
        (*v++) = { c0 * -r1, 0 };
        (*v++) = { c1 * -r1, 0 };
    }

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(o, up, 1.0f));
    dd->DrawLines(v - lines, lines);
    dd->PopTransform3D();
}

void DD::FillRing(Draw* dd, Vec3f o, float r, float w, Vec3f up)
{
    int s = 1 << dd->FindLOD3(o, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec3f tris[kSubdivisions * 12];
    Vec3f* v = tris;

    w *= 0.5f;
    float r0 = r - w;
    float r1 = r + w;

    for (int i = 0; i < kSubdivisions; i += s)
    {
        Vec2f c0 = cv[  i  ];
        Vec2f c1 = cv[i + s];

        (*v++) = { c0 * +r1, 0 };
        (*v++) = { c1 * +r1, 0 };
        (*v++) = { c0 * +r0, 0 };
        (*v++) = { c0 * +r0, 0 };
        (*v++) = { c1 * +r1, 0 };
        (*v++) = { c1 * +r0, 0 };

        (*v++) = { c0 * -r1, 0 };
        (*v++) = { c1 * -r1, 0 };
        (*v++) = { c0 * -r0, 0 };
        (*v++) = { c0 * -r0, 0 };
        (*v++) = { c1 * -r1, 0 };
        (*v++) = { c1 * -r0, 0 };
    }

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(o, up, 1.0f));
    dd->DrawTriangles(v - tris, tris);
    dd->PopTransform3D();
}

namespace
{
    Vec3f* DrawBand(Vec3f* v, int s, float r0, float z0, float r1, float z1)
    {
        const Vec2f* cv = sCircleVertices;

        for (int j = 0; j < kSubdivisions; j += s)
        {
            Vec2f c0 = cv[  j  ] * r0;
            Vec2f c1 = cv[  j  ] * r1;
            Vec2f c2 = cv[j + s] * r1;

            (*v++) = Vec3f( c0, z0);
            (*v++) = Vec3f( c1, z1);

            (*v++) = Vec3f( c1, z1);
            (*v++) = Vec3f( c2, z1);

            (*v++) = Vec3f(-c0, z0);
            (*v++) = Vec3f(-c1, z1);

            (*v++) = Vec3f(-c1, z1);
            (*v++) = Vec3f(-c2, z1);
        }

        return v;
    }

    Vec3f* DrawCaps(Vec3f* v, int s, float h0, float h1)
    {
        const Vec2f* cv = sCircleVertices;

        Vec3f pole0(0.0f, 0.0f, h0);
        Vec3f pole1(0.0f, 0.0f, h1);

        float r = cv[s].x;
        float z0 = h0 + (cv[s].y + 1);
        float z1 = h1 - (cv[s].y + 1);

        for (int i = 0; i < kSubdivisions; i += s)
        {
            Vec2f c1 = cv[  i  ] * r;
            Vec2f c2 = cv[i + s] * r;

            (*v++) = pole0;
            (*v++) = Vec3f( c1, z0);

            (*v++) = Vec3f( c1, z0);
            (*v++) = Vec3f( c2, z0);

            (*v++) = pole0;
            (*v++) = Vec3f(-c1, z0);

            (*v++) = Vec3f(-c1, z0);
            (*v++) = Vec3f(-c2, z0);

            (*v++) = pole1;
            (*v++) = Vec3f(cv[i] *  r, z1);

            (*v++) = pole1;
            (*v++) = Vec3f(cv[i] * -r, z1);
        }

        return v;
    }
}

void DD::DrawSphere(Draw* dd, Vec3f origin, float r)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    dd->PushTransform3D();
    dd->PreTransform3D(SphereTransform(origin, r));

    Vec3f lines[kSubdivisions * 12];
    Vec3f* v;

    // middle bands
    for (int i = s; i < kSubdivisions - s; i += s)
    {
        v = DrawBand(lines, s, cv[i].x, cv[i].y, cv[i + s].x, cv[i + s].y);
        dd->DrawLines(v - lines, lines);
    }

    // caps
    v = DrawCaps(lines, s, -1, 1);
    dd->DrawLines(v - lines, lines);

    dd->PopTransform3D();
}

namespace
{
    Vec3f* FillBand(Vec3f* v, int s, float r0, float z0, float r1, float z1)
    {
        const Vec2f* cv = sCircleVertices;

        Vec2f c00 = cv[0] * r0;
        Vec2f c10 = cv[0] * r1;

        for (int j = 0; j < kSubdivisions; j += s)
        {
            Vec2f c01 = cv[j + s] * r0;
            Vec2f c11 = cv[j + s] * r1;

            (*v++) = Vec3f( c00, z0);
            (*v++) = Vec3f( c01, z0);
            (*v++) = Vec3f( c11, z1);

            (*v++) = Vec3f( c11, z1);
            (*v++) = Vec3f( c10, z1);
            (*v++) = Vec3f( c00, z0);

            (*v++) = Vec3f(-c00, z0);
            (*v++) = Vec3f(-c01, z0);
            (*v++) = Vec3f(-c11, z1);

            (*v++) = Vec3f(-c11, z1);
            (*v++) = Vec3f(-c10, z1);
            (*v++) = Vec3f(-c00, z0);

            c00 = c01;
            c10 = c11;
        }

        return v;
    }

    Vec3f* FillCaps(Vec3f* v, int s, float h0, float h1)
    {
        const Vec2f* cv = sCircleVertices;

        Vec3f pole0(0.0f, 0.0f, h0);
        Vec3f pole1(0.0f, 0.0f, h1);

        float r = cv[s].x;
        float z0 = h0 + (cv[s].y + 1);
        float z1 = h1 - (cv[s].y + 1);

        for (int i = 0; i < kSubdivisions; i += s)
        {
            (*v++) = pole0;
            (*v++) = Vec3f(cv[i + s] *  r, z0);
            (*v++) = Vec3f(cv[  i  ] *  r, z0);

            (*v++) = pole0;
            (*v++) = Vec3f(cv[i + s] * -r, z0);
            (*v++) = Vec3f(cv[  i  ] * -r, z0);

            (*v++) = pole1;
            (*v++) = Vec3f(cv[  i  ] *  r, z1);
            (*v++) = Vec3f(cv[i + s] *  r, z1);

            (*v++) = pole1;
            (*v++) = Vec3f(cv[  i  ] * -r, z1);
            (*v++) = Vec3f(cv[i + s] * -r, z1);
        }

        return v;
    }
}

void DD::FillSphere(Draw* dd, Vec3f origin, float r)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;
    Vec3f tris[kSubdivisions * 12];
    Vec3f* v;

    dd->PushTransform3D();
    dd->PreTransform3D(SphereTransform(origin, r));

    // middle bands
    for (int i = s; i < kSubdivisions - s; i += s)
    {
        v = FillBand(tris, s, cv[i].x, cv[i].y, cv[i + s].x, cv[i + s].y);
        dd->DrawTriangles(v - tris, tris);
    }

    // caps
    v = FillCaps(tris, s, -1, 1);
    dd->DrawTriangles(v - tris, tris);

    dd->PopTransform3D();
}

void DD::DrawCone(Draw* dd, Vec3f origin, Vec3f up, float h, float r)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec3f lines[kSubdivisions * 8];
    Vec3f* v = lines;

    Vec3f apex(0.0f, 0.0f, h / r);

    for (int i = 0; i < kSubdivisions; i += s)
    {
        Vec2f c0 = cv[  i  ];
        Vec2f c1 = cv[i + s];

        (*v++) = apex;
        (*v++) = { c0, 0 };
        (*v++) = { c0, 0 };
        (*v++) = { c1, 0 };

        (*v++) = apex;
        (*v++) = { -c0, 0 };
        (*v++) = { -c0, 0 };
        (*v++) = { -c1, 0 };
    }

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));
    dd->DrawLines(v - lines, lines);
    dd->PopTransform3D();
}

void DD::FillCone(Draw* dd, Vec3f origin, Vec3f up, float h, float r)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;

    Vec3f tris[kSubdivisions * 12];
    Vec3f* v = tris;

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));

    Vec3f apex(0.0f, 0.0f, h / r);

    for (int i = 0; i < kSubdivisions; i += s)
    {
        Vec2f c0 = cv[  i  ];
        Vec2f c1 = cv[i + s];

        (*v++) = apex;
        (*v++) = { c0, 0 };
        (*v++) = { c1, 0 };

        (*v++) = vl_zero;
        (*v++) = { c1, 0 };
        (*v++) = { c0, 0 };

        (*v++) = apex;
        (*v++) = { -c0, 0 };
        (*v++) = { -c1, 0 };

        (*v++) = vl_zero;
        (*v++) = { -c1, 0 };
        (*v++) = { -c0, 0 };
    }

    dd->DrawTriangles(v - tris, tris);
    dd->PopTransform3D();
}

void DD::DrawCylinder(Draw* dd, Vec3f origin, Vec3f up, float h, float r)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    h /= r;

    Vec3f lines[kSubdivisions * 12];
    Vec3f* v;

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));

    v = DrawBand(lines, s, 1, 0, 1, h);
    dd->DrawLines(v - lines, lines);

    DrawCircle(dd, Vec3f(vl_0), 1);

    dd->PopTransform3D();
}

void DD::FillCylinder(Draw* dd, Vec3f origin, Vec3f up, float h, float r)
{
    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    h /= r;

    Vec3f tris[kSubdivisions * 12];
    Vec3f* v;

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));

    v = FillBand(tris, s, 1, 0, 1, h);
    dd->DrawTriangles(v - tris, tris);

    FillCircle(dd, Vec3f(0, 0, h), 1, vl_pz);
    FillCircle(dd, Vec3f(0, 0, 0), 1, vl_nz);

    dd->PopTransform3D();
}

void DD::DrawCapsule(Draw* dd, Vec3f origin, Vec3f up, float h, float r)
{
    if (h < 2 * r)  // avoid end caps overlapping by shrinking r.
        r = h / 2;

    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;
    int e = kSubdivisions / 2;

    h /= r;

    Vec3f lines[kSubdivisions * 12];
    Vec3f* v;

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));

    // bottom quads
    for (int i = s; i < e; i += s)
    {
        v = DrawBand(lines, s, cv[i].x, cv[i].y + 1, cv[i + s].x, cv[i + s].y + 1);
        dd->DrawLines(v - lines, lines);
    }

    // cylinder
    if (h > 2)
    {
        v = DrawBand(lines, s, 1, 1, 1, h - 1);
        dd->DrawLines(v - lines, lines);
    }

    // top quads
    for (int i = e; i < kSubdivisions - s; i += s)
    {
        v = DrawBand(lines, s, cv[i].x, cv[i].y + h - 1, cv[i + s].x, cv[i + s].y + h - 1);
        dd->DrawLines(v - lines, lines);
    }

    // caps
    v = DrawCaps(lines, s, 0, h);
    dd->DrawLines(v - lines, lines);

    dd->PopTransform3D();
}

void DD::FillCapsule(Draw* dd, Vec3f origin, Vec3f up, float h, float r)
{
    if (h < 2 * r)  // avoid end caps overlapping by shrinking r.
        r = h / 2;

    int s = 1 << dd->FindLOD3(origin, r);
    if (s >= kSubdivisions)
        return;

    const Vec2f* cv = sCircleVertices;
    int e = kSubdivisions / 2;  // equator index

    h /= r;

    Vec3f tris[kSubdivisions * 12];
    Vec3f* v;

    dd->PushTransform3D();
    dd->PreTransform3D(RadialTransform(origin, up, r));

    // bottom quads
    for (int i = s; i < e; i += s)
    {
        v = FillBand(tris, s, cv[i].x, cv[i].y + 1, cv[i + s].x, cv[i + s].y + 1);
        dd->DrawTriangles(v - tris, tris);
    }

    // cylinder
    if (h > 2)
    {
        v = FillBand(tris, s, 1, 1, 1, h - 1);
        dd->DrawTriangles(v - tris, tris);
    }

    // top quads
    for (int i = e; i < kSubdivisions - s; i += s)
    {
        v = FillBand(tris, s, cv[i].x, cv[i].y + h - 1, cv[i + s].x, cv[i + s].y + h - 1);
        dd->DrawTriangles(v - tris, tris);
    }

    // caps
    v = FillCaps(tris, s, 0, h);
    dd->DrawTriangles(v - tris, tris);

    dd->PopTransform3D();
}

namespace
{
    const float kEquilateralY = std::sqrt(3.0f);
}

const float DD::kFAHShape = kEquilateralY;
const Vec3f DD::kFAShape (0.5f, kEquilateralY, kEquilateralY);
const Vec3f DD::kFLAShape(0.25f, 1.0f, kEquilateralY);

void DD::FillArrowHead(Draw* dd, Vec3f p, Vec3f d, float size, Vec3f up, float ss)
{
    d = norm_safe(d);
    Vec3f u = norm_safe(cross(up, d));

    Vec3f triangle[] =
    {
        p + u * size,
        p - u * size,
        p + d * size * kEquilateralY * ss
    };

    dd->DrawTriangles(HL_SIZE(triangle), triangle);
}

void DD::FillArrow(Draw* dd, Vec3f p, Vec3f d, float size, Vec3f up, Vec3f ss)
{
    d = norm_safe(d);
    Vec3f u = norm_safe(cross(up, d));

    ss *= size;

    Vec3f quad[] =
    {
        p + u * ss.x - d * ss.y,
        p - u * ss.x - d * ss.y,
        p + u * ss.x,
        p - u * ss.x
    };

    FillRect(dd, quad);

    Vec3f triangle[] =
    {
        p + u * size,
        p - u * size,
        p + d * ss.z
    };

    dd->DrawTriangles(HL_SIZE(triangle), triangle);
}

void DD::FillLineArrow(Draw* dd, Vec3f v0, Vec3f v1, float size, Vec3f up, Vec3f ss)
{

    Vec3f d = v1 - v0;
    float r = len(d);
    Vec3f n = d / (r + 1e-6f);
    Vec3f u = norm_safe(cross(up, n));

    ss *= size;

    if (r <= 1e-6f)
    {
        FillCircle(dd, v0, ss.x);
        return;
    }
    else if (r <= ss.z)
    {
        v0 += 0.5f * (d - n * ss.z);
        v1 = v0 + n * ss.z;
    }
    else
    {
        Vec3f vm = v1 - n * ss.z;

        Vec3f quad[] =
        {
            v0 + u * ss.x,
            v0 - u * ss.x,
            vm + u * ss.x,
            vm - u * ss.x
        };

        FillRect(dd, quad);

        v0 = vm;
    }

    Vec3f triangle[] =
    {
        v0 + u * ss.y,
        v0 - u * ss.y,
        v1
    };

    dd->DrawTriangles(HL_SIZE(triangle), triangle);
}

Vec2f DD::DrawTextF(Draw* dd, float x, float y, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawText(dd, { x, y }, vl_0, dd->mScratchString.c_str());
}

Vec2f DD::DrawTextCentredF(Draw* dd, float x, float y, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawTextCentred(dd, { x, y }, vl_0, dd->mScratchString.c_str());
}

Vec2f DD::DrawTextF(Draw* dd, Vec2f c, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawText(dd, c, vl_0, dd->mScratchString.c_str());
}

Vec2f DD::DrawTextCentredF(Draw* dd, Vec2f c, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawTextCentred(dd, c, vl_0, dd->mScratchString.c_str());
}

Vec2f DD::DrawText(Draw* dd, Vec2f c, Vec2f o, const char* str) // draw with top-left point x,y
{
    // Switch -ve values to other side of the screen...

    if (!dd->Has2DTransform() && (c.x < 0 || c.y < 0))
    {
        Vec2f ss = dd->ScreenSize();
        Vec2f ts = dd->TextSize(str);

        if (c.x < 0)
            c.x += ss.x - ts.x;

        if (c.y < 0)
            c.y += ss.y - ts.y;
    }

    return dd->DrawText(c, o, str);
}

Vec2f DD::DrawTextCentred(Draw* dd, Vec2f c, Vec2f o, const char* str)
{
    Vec2f ts = dd->TextSize(str);
    return dd->DrawText(c, o - 0.5f * ts, str);
}

Vec2f DD::DrawTextF(Draw* dd, Vec2f c, Vec2f o, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawText(dd, c, o, dd->mScratchString.c_str());
}

Vec2f DD::DrawTextCentredF(Draw* dd, Vec2f c, Vec2f o, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawTextCentred(dd, c, o, dd->mScratchString.c_str());
}

Vec2f DD::DrawText(Draw* dd, Vec3f p, Vec2f o, const char* str)
{
    return dd->DrawText(p, o, str);
}

Vec2f DD::DrawTextF(Draw* dd, Vec3f p, Vec2f o, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return dd->DrawText(p, o, dd->mScratchString.c_str());
}

Vec2f DD::DrawTextCentred(Draw* dd, Vec3f p, Vec2f o, const char* str)
{
    Vec2f ts = dd->TextSize(str);

    return dd->DrawText(p, o - 0.5f * ts, str);
}

Vec2f DD::DrawTextCentredF(Draw* dd, Vec3f p, Vec2f o, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    VFormat(&dd->mScratchString, format, args);
    va_end(args);

    return DrawTextCentred(dd, p, o, dd->mScratchString.c_str());
}

// --- DrawTextRect ----------------------------------------------------------

namespace
{
    inline Vec2f FindScreenCoords(const Vec3f& p, const Mat4f& toClip, Vec2f screenSize)
    {
        Vec2f sp = p.x * toClip.x.xy + p.y * toClip.y.xy + p.z * toClip.z.xy + toClip.w.xy;
        sp /=      p.x * toClip.x.w  + p.y * toClip.y.w  + p.z * toClip.z.w  + toClip.w.w;

        sp.y = -sp.y;
        sp = (sp + vl_1) * 0.5f;
        sp *= screenSize;

        return sp;
    }
}

DrawTextRect::DrawTextRect()
{
}

DrawTextRect::DrawTextRect(const Vec4f& bgr, const Vec4f& fgr) :
    mRectColour(bgr),
    mTextColour(fgr)
{
}

DrawTextRect& DrawTextRect::Clear()
{
    mColours.clear();
    mLines.clear();
    return *this;
}

DrawTextRect& DrawTextRect::SetColour(Vec3f c)
{
    mTextColour = { c, 1 };
    return *this;
}

DrawTextRect& DrawTextRect::SetColour(Vec4f c)
{
    mTextColour = c;
    return *this;
}

DrawTextRect& DrawTextRect::Print(const char* s)
{
    mColours.push_back(mTextColour);
    mLines.push_back(s);

    SplitLines();
    return *this;
}

DrawTextRect& DrawTextRect::Printf(const char* format, ...)
{
    va_list args;
    va_start(args, format);

    mColours.push_back(mTextColour);
    mLines.push_back({});
    VFormat(&mLines.back(), format, args);

    SplitLines();
    return *this;
}

void DD::DrawTextRect::DrawText(Draw* dd, Vec2f os, Vec2f so)
{
    int numLines = size_i(mLines);
    if (numLines == 0)
        return;

    if (!mUseTransform)
    {
        os = HApply(os, dd->Transform2D());
        dd->PushTransform2D();
        dd->ClearTransform2D();
    }

    Vec2f ts = FindTextSize(dd);

    ts   += Vec2f(2.0f * mBorderPad);
    ts.y += mLinePad * (numLines - 1);

    Vec2f sp = os + Vec2f(so.x, so.y);
    Vec2f ss = sp;

    if (so.x < 0)
        ss.x -= ts.x;
    if (so.y < 0)
        ss.y -= ts.y;

    Vec2f pt = ss + Vec2f{mBorderPad};

    Vec2f r0 = ss;
    Vec2f r1 = ss + ts;

    if (mRectColour.w > 0.0f)
    {
        SetColourAlpha(dd, mRectColour);
        FillRect(dd, r0, r1);
    }

    if (mBorderColour.x >= 0.0f)
    {
        ::SetColour(dd, mBorderColour);
        SetAlpha(dd, 1.0f);
        DrawRect(dd, r0, r1);
        DrawLine(dd, os, sp);
    }

    for (int i = 0; i < numLines; i++)
    {
        SetColourAlpha(dd, mColours[i]);

        pt.y += dd->DrawText(pt, vl_0, mLines[i].c_str()).y + mLinePad;
    }

    if (!mUseTransform)
        dd->PopTransform2D();
}

void DD::DrawTextRect::DrawText(Draw* dd, Vec3f p, Vec2f so)
{
    p = HApply(p, dd->Transform3D());
    const Mat4f& worldToClip = dd->WorldToClip();

    float cz = p.x * worldToClip.x.w + p.y * worldToClip.y.w + p.z * worldToClip.z.w + worldToClip.w.w;

    // don't render if behind camera
    if (cz < 0.0f)
        return;

    int numLines = size_i(mLines);
    if (numLines == 0)
        return;

    Vec2f ts = FindTextSize(dd);

    ts   += Vec2f(2.0f * mBorderPad);
    ts.y += mLinePad * (numLines - 1);

    Vec2f os = FindScreenCoords(p, worldToClip, dd->ScreenSize());
    os.x = floorf(os.x);
    os.y = floorf(os.y);

    Vec2f sp = os + Vec2f(so.x, -so.y);
    Vec2f ss = sp;

    if (so.x < 0)
        ss.x -= ts.x;
    if (so.y > 0)
        ss.y -= ts.y;

    Vec2f pt = ss + Vec2f{mBorderPad};

    Vec2f r0 = ss;
    Vec2f r1 = ss + ts;

    dd->PushTransform2D();

    if (!mUseTransform)
        dd->ClearTransform2D();
    else
    {
        // goal here is for scale and rotation to apply, but maintain the anchor point 'os' in screen space.
        Mat3f m = dd->Transform2D();
        m.z.xy = -os * m.AsMat2() + os;  // Apply around 'os' only
        dd->SetTransform2D(m);
    }

    if (mRectColour.w > 0.0f)
    {
        SetColourAlpha(dd, mRectColour);
        FillRect(dd, r0, r1);
    }

    if (mBorderColour.x >= 0.0f)
    {
        ::SetColour(dd, mBorderColour);
        SetAlpha(dd, 1.0f);
        DrawRect(dd, r0, r1);
        DrawLine(dd, os, sp);
    }

    for (int i = 0; i < numLines; i++)
    {
        SetColourAlpha(dd, mColours[i]);

        pt.y += dd->DrawText(pt, vl_0, mLines[i].c_str()).y + mLinePad;
    }

    dd->PopTransform2D();
}

Vec2f DD::DrawTextRect::RectSize(const Draw* draw) const
{
    Vec2f padding = {2.0f * mBorderPad, 2.0f * mBorderPad + mLinePad * (mLines.size() - 1)};
    return FindTextSize(draw) + padding;
}

// protected

Vec2f DrawTextRect::FindTextSize(const Draw* draw) const
{
    Vec2f result = vl_0;

    for (int i = 0, n = size_i(mLines); i < n; i++)
    {
        Vec2f ls = draw->TextSize(mLines[i].c_str());

        result.x = vl_max(result.x, ls.x);
        result.y += ls.y;
    }

    return result;
}

void DD::DrawTextRect::SplitLines()
{
    while (true)
    {
        const char* start = mLines.back().c_str();
        const char* lf = strchr(start, '\n');
        if (!lf)
            break;

        String nextLine(lf + 1);
        if (lf > start && lf[-1] == '\r')
            lf--;
        mLines.back().erase(lf - start);

        mLines  .push_back(HL_MOVE(nextLine));
        mColours.push_back(mColours.back());
    }
}

// -----------------------------------------------------------------------------
// MARK: - Core Draw class -

namespace
{
    struct RenderState
    {
        float  mInvAdd   = 1.0f;          // Inverse additive factor, 1 for normal blending, 0 for completely additive
        Colour mRGB      = kColourWhite;  // source un-premultiplied RGB channels
        float  mAlpha    = 1.0f;          // alpha channel
        float  mAlphaRGB = 1.0f;          // alpha to premultiply rgb by

        RGBA8  mRGBA8    = kRGBA8WhiteA1;  // composed colour in premultiplied form
        int    mLOD      = -1;
    };

    inline Mat3f ScreenTransform(Vec2f invScreenSize)
    {
        return Mat3f
        (
            {  invScreenSize.x * 2.0f, 0.0f, 0.0f },
            { 0.0f, -invScreenSize.y * 2.0f, 0.0f },
            { -1.0f, 1.0f, 1.0f }
        );
    }

    inline Mat3f ScreenTransform(const Mat3f& transform2, Vec2f invScreenSize)
    {
        Mat3f m(transform2);
        m *= ScreenTransform(invScreenSize);
        return m;
    }
}

struct DD::DrawInternal : RenderState
{
    // Render data
    Array<DrawVertex2D>     mLines2D;
    Array<DrawVertex2D>     mTris2D;
    Array<DrawVertexText2D> mText2D;

    Array<DrawVertex3D>     mLines3D;
    Array<DrawVertex3D>     mTris3D;
    Array<DrawVertexText3D> mText3D;

    // if in char mode where the client handles text rasterisation
    Array<DrawTextInfo>     mTextInfo2D;
    Array<DrawTextInfo>     mTextInfo3D;
    Array<char>             mTextChars;

    // Colour state
    Array<RenderState> mColourStack;

    // LOD
    float mLODScale   = 3.0f;

    // 2D as 3D
    int mBeginLines2D = -1;
    int mBeginTris2D  = -1;
    int mBeginText2D  = -1;

    // Font info
    float mLineHeight    = 14.0f;
    float mMonoWidth     = 8.0f;  // if no font table

    int   mFirstGlyph   = 0;
    int   mGlyphCount   = 0;
    int   mInvalidGlyph = 0;
    bool  mGlyphUVScale = true;

    Array<DrawGlyph> mGlyphs;

    // Render
    DrawRenderOptionSet mOptions = kDrawRenderOptionDefaults;

    String mScratch;  // Scratch string to avoid per-frame allocs

    // Helpers
    void AddTextInfo(Vec2f sc, const char* str, Array<DrawTextInfo>* textInfo)
    {
        DrawTextInfo info;

        info.coord = sc;
        info.colour = mRGBA8;
        info.offset = size_i(mTextChars);
        info.len = (int) strlen(str);

        mTextChars.insert(mTextChars.end(), str, str + info.len + 1);
        textInfo->push_back(info);
    }

    Vec2f AddGlyphs(const Mat3f& m, Vec2f c, const char* str, Array<DrawVertexText2D>* verts)
    {
        HL_ASSERT(!mGlyphs.empty() && mInvalidGlyph >= 0 && mInvalidGlyph < size_i(mGlyphs));

        float w = 0.0f;

        while (*str)
        {
            int gi = *str++ - mFirstGlyph;
            if (gi < 0 || gi >= mGlyphCount)
                gi = mInvalidGlyph;

            const DrawGlyph& glyph = mGlyphs[gi];

            Vec2f gp0(glyph.x0, glyph.y0);
            Vec2f gp1(glyph.x0, glyph.y1);
            Vec2f gp2(glyph.x1, glyph.y1);
            Vec2f gp3(glyph.x1, glyph.y0);

            Vec2f gc0(glyph.s0, glyph.t0);
            Vec2f gc1(glyph.s0, glyph.t1);
            Vec2f gc2(glyph.s1, glyph.t1);
            Vec2f gc3(glyph.s1, glyph.t0);

            gp0 = HApply(gp0 + c, m);
            gp1 = HApply(gp1 + c, m);
            gp2 = HApply(gp2 + c, m);
            gp3 = HApply(gp3 + c, m);

            if (mOptions & kDrawRenderTextTris)
            {
                verts->push_back(DrawVertexText2D(gp0, gc0, mRGBA8));
                verts->push_back(DrawVertexText2D(gp1, gc1, mRGBA8));
                verts->push_back(DrawVertexText2D(gp2, gc2, mRGBA8));

                verts->push_back(DrawVertexText2D(gp2, gc2, mRGBA8));
                verts->push_back(DrawVertexText2D(gp3, gc3, mRGBA8));
                verts->push_back(DrawVertexText2D(gp0, gc0, mRGBA8));
            }
            else
            {
                verts->push_back(DrawVertexText2D(gp0, gc0, mRGBA8));
                verts->push_back(DrawVertexText2D(gp1, gc1, mRGBA8));
                verts->push_back(DrawVertexText2D(gp2, gc2, mRGBA8));
                verts->push_back(DrawVertexText2D(gp3, gc3, mRGBA8));
            }

            c.x += glyph.w;
            w += glyph.w;
        }

        return Vec2f(w, mLineHeight);
    }
};

// --- Draw --------------------------------------------------------------

Draw::Draw() : mInternal(new DrawInternal)
{
}

Draw::Draw(int w, int h) :
    mScreenSize(float(w), float(h)),
    mInternal(new DrawInternal)
{
    mInvScreenSize = Vec2f(vl_one) / mScreenSize;
}

Draw::~Draw()
{
    delete mInternal;
}

void Draw::Reset()
{
    mInternal->mRGB = kColourWhite;

    mInternal->mInvAdd   = 1.0f;
    mInternal->mAlpha    = 1.0f;
    mInternal->mAlphaRGB = 1.0f;
    mInternal->mRGBA8    = kRGBA8WhiteA1;

    mTransform2D = vl_I;
    mTransform3D = vl_I;
    // don't clear the stack, a caller may be surrounding us
    // with a push/pop.
}

void DD::Draw::Push()
{
    PushRenderState();
    PushTransform2D();
    PushTransform3D();
}

void DD::Draw::Pop()
{
    PopRenderState();
    PopTransform2D();
    PopTransform3D();
}

void Draw::SetColour(const Vec3f& rgb)
{
    mInternal->mRGB = rgb;

    RGBA8 c = ToRGBA8(rgb * mInternal->mAlphaRGB);

    mInternal->mRGBA8.r = c.r;
    mInternal->mRGBA8.g = c.g;
    mInternal->mRGBA8.b = c.b;
}

void Draw::SetAlpha(float alpha)
{
    if (mInternal->mOptions & kDrawRenderNoPremulAlpha)
    {
        mInternal->mAlpha    = alpha;
        mInternal->mAlphaRGB = 1.0f;
    }
    else
    {
        mInternal->mAlpha    = alpha * mInternal->mInvAdd;
        mInternal->mAlphaRGB = alpha;
    }

    mInternal->mRGBA8 = ToRGBA8({ mInternal->mRGB * mInternal->mAlphaRGB, mInternal->mAlpha });
}

void Draw::SetAdditive(float amount)
{
    if (!(mInternal->mOptions & kDrawRenderNoPremulAlpha))
    {
        mInternal->mInvAdd = 1.0f - amount;
        mInternal->mAlpha  = mInternal->mAlphaRGB * mInternal->mInvAdd;
    }

    mInternal->mRGBA8.a = ToU8(mInternal->mAlpha);
}

int DD::Draw::SetLOD(int lod)
{
    int result = mInternal->mLOD;
    mInternal->mLOD = lod;
    return result;
}

void DD::Draw::PushRenderState()
{
    mInternal->mColourStack.push_back(*mInternal);
}

void DD::Draw::PopRenderState()
{
    *static_cast<RenderState*>(mInternal) = mInternal->mColourStack.back();
    mInternal->mColourStack.pop_back();
}

// --- 2D ----------------------------------------------------------------------

void Draw::DrawLines(int numVerts, const Vec2f points[], const Vec4f colours[])
{
    HL_ASSERT((numVerts % 2) == 0);

    if (numVerts < 2)
        return;

    Mat3f m = ScreenTransform(mTransform2D, mInvScreenSize);

    int lastN = size_i(mInternal->mLines2D);
    mInternal->mLines2D.resize(lastN + numVerts);

    if (colours)
        for (int i = 0; i < numVerts; i++)
            mInternal->mLines2D[lastN + i] = DrawVertex2D(HApply(points[i], m), colours[i]);
    else
        for (int i = 0; i < numVerts; i++)
            mInternal->mLines2D[lastN + i] = DrawVertex2D(HApply(points[i], m), mInternal->mRGBA8);
}

void Draw::DrawLineStrip(int numVerts, const Vec2f points[], const Vec4f colours[])
{
    if (numVerts < 2)
        return;

    Mat3f m = ScreenTransform(mTransform2D, mInvScreenSize);

    int cursor = size_i(mInternal->mLines2D);
    mInternal->mLines2D.resize(cursor + 2 * (numVerts - 1));

    Vec2f p0 = HApply(points[0], m);

    if (colours)
    {
        for (int i = 0; i < numVerts - 1; i++)
        {
            Vec2f p1 = HApply(points[i + 1], m);
            mInternal->mLines2D[cursor++] = DrawVertex2D(p0, colours[i + 0]);
            mInternal->mLines2D[cursor++] = DrawVertex2D(p1, colours[i + 1]);
            p0 = p1;
        }
    }
    else
    {
        for (int i = 0; i < numVerts - 1; i++)
        {
            Vec2f p1 = HApply(points[i + 1], m);
            mInternal->mLines2D[cursor++] = DrawVertex2D(p0, mInternal->mRGBA8);
            mInternal->mLines2D[cursor++] = DrawVertex2D(p1, mInternal->mRGBA8);
            p0 = p1;
        }
    }
}

void Draw::DrawTriangles(int numVerts, const Vec2f points[], const Vec4f colours[])
{
    HL_ASSERT((numVerts % 3) == 0);

    if (numVerts < 3)
        return;

    Mat3f m = ScreenTransform(mTransform2D, mInvScreenSize);

    int lastN = size_i(mInternal->mTris2D);
    mInternal->mTris2D.resize(lastN + numVerts);

    if (colours)
        for (int i = 0; i < numVerts; i++)
            mInternal->mTris2D[lastN + i] = DrawVertex2D(HApply(points[i], m), colours[i]);
    else
        for (int i = 0; i < numVerts; i++)
            mInternal->mTris2D[lastN + i] = DrawVertex2D(HApply(points[i], m), mInternal->mRGBA8);
}

Vec2f Draw::DrawText(Vec2f c, Vec2f o, const char* str) // draw with top-left point x,y
{
    c += o;

    Mat3f m = ScreenTransform(mTransform2D, mInvScreenSize);

    if (!mInternal->mGlyphs.empty())
        return mInternal->AddGlyphs(m, c, str, &mInternal->mText2D);

    mInternal->AddTextInfo(HApply(c, m), str, &mInternal->mTextInfo2D);
    return TextSize(str);
}

Vec2f Draw::DrawText(Vec3f p, Vec2f o, const char* str)  // draw with top-left point x,y
{
    p = HApply(p, mTransform3D);

    float cz = p.x * mWorldToClip.x.w + p.y * mWorldToClip.y.w + p.z * mWorldToClip.z.w + mWorldToClip.w.w;

    if (cz < 0.0f)  // don't render if behind camera
        return vl_0;

    Vec2f os = ::FindScreenCoords(p, mWorldToClip, mScreenSize);
    Mat3f m = mTransform2D;
    m.z.xy = -os * m.AsMat2() + os;  // Apply around 'os' only

    m = ScreenTransform(m, mInvScreenSize);
    os += o;

    if (!mInternal->mGlyphs.empty())
        return mInternal->AddGlyphs(m, os, str, &mInternal->mText3D);

    mInternal->AddTextInfo(HApply(os, m), str, &mInternal->mTextInfo3D);
    return TextSize(str);
}

void Draw::SetTransform2D(const Mat3f& m)
{
    mTransform2D = m;
}

void Draw::PreTransform2D(const Mat3f& m)
{
    mTransform2D = m * mTransform2D;
}

void Draw::ClearTransform2D()
{
    mTransform2D = vl_I;
}

void Draw::PushTransform2D()
{
    mTransformStack2D.push_back(mTransform2D);
}

void Draw::PopTransform2D()
{
    HL_ASSERT(!mTransformStack2D.empty());

    mTransform2D = mTransformStack2D.back();
    mTransformStack2D.pop_back();
}

// --- 3D ----------------------------------------------------------------------

void Draw::DrawLines(int numVerts, const Vec3f points[], const Vec4f colours[])
{
    HL_ASSERT((numVerts % 2) == 0);

    if (numVerts < 2)
        return;

    int lastN = size_i(mInternal->mLines3D);
    mInternal->mLines3D.resize(lastN + numVerts);

    if (colours)
        for (int i = 0; i < numVerts; i++)
            mInternal->mLines3D[lastN + i] = DrawVertex3D(HApply(points[i], mTransform3D), colours[i]);
    else
        for (int i = 0; i < numVerts; i++)
            mInternal->mLines3D[lastN + i] = DrawVertex3D(HApply(points[i], mTransform3D), mInternal->mRGBA8);
}

void Draw::DrawLineStrip(int numVerts, const Vec3f points[], const Vec4f colours[])
{
    if (numVerts < 2)
        return;

    int cursor = size_i(mInternal->mLines3D);
    mInternal->mLines3D.resize(cursor + 2 * (numVerts - 1));

    Vec3f p0 = HApply(points[0], mTransform3D);

    if (colours)
    {
        for (int i = 0; i < numVerts - 1; i++)
        {
            Vec3f p1 = HApply(points[i + 1], mTransform3D);
            mInternal->mLines3D[cursor++] = DrawVertex3D(p0, colours[i + 0]);
            mInternal->mLines3D[cursor++] = DrawVertex3D(p1, colours[i + 1]);
            p0 = p1;
        }
    }
    else
    {
        for (int i = 0; i < numVerts - 1; i++)
        {
            Vec3f p1 = HApply(points[i + 1], mTransform3D);
            mInternal->mLines3D[cursor++] = DrawVertex3D(p0, mInternal->mRGBA8);
            mInternal->mLines3D[cursor++] = DrawVertex3D(p1, mInternal->mRGBA8);
            p0 = p1;
        }
    }
}

void Draw::DrawTriangles(int numVerts, const Vec3f points[], const Vec4f colours[])
{
    HL_ASSERT((numVerts % 3) == 0);

    if (numVerts < 3)
        return;

    int lastN = size_i(mInternal->mTris3D);
    mInternal->mTris3D.resize(lastN + numVerts);

    if (colours)
        for (int i = 0; i < numVerts; i++)
            mInternal->mTris3D[lastN + i] = DrawVertex3D(HApply(points[i], mTransform3D), colours[i]);
    else
        for (int i = 0; i < numVerts; i++)
            mInternal->mTris3D[lastN + i] = DrawVertex3D(HApply(points[i], mTransform3D), mInternal->mRGBA8);
}

void Draw::SetTransform3D(const Mat4f& m)
{
    mTransform3D = m;
}

void Draw::PreTransform3D(const Mat4f& m)
{
    mTransform3D = m * mTransform3D;
}

void Draw::ClearTransform3D()
{
    mTransform3D = vl_I;
}

void Draw::PushTransform3D()
{
    mTransformStack3D.push_back(mTransform3D);
}

void Draw::PopTransform3D()
{
    HL_ASSERT(!mTransformStack3D.empty());

    mTransform3D = mTransformStack3D.back();
    mTransformStack3D.pop_back();
}

void Draw::Begin2DAs3D()
{
    HL_ASSERT_F(mInternal->mBeginLines2D < 0, "Can't nest 2DAs3D scopes");

    mInternal->mBeginLines2D = (int) mInternal->mLines2D.size();
    mInternal->mBeginTris2D  = (int) mInternal->mTris2D .size();
    mInternal->mBeginText2D  = (int) mInternal->mText2D .size();
}

void Draw::End2DAs3D()
{
    HL_ASSERT_F(mInternal->mBeginLines2D >= 0, "Unpaired End2DAs3D");

    Vec2f aspect = mScreenSize.x > mScreenSize.y ? Vec2f(mScreenSize.x /mScreenSize.y, 1) : Vec2f(1, mScreenSize.y / mScreenSize.x);

    for (int i = mInternal->mBeginLines2D; i < (int) mInternal->mLines2D.size(); i++)
        mInternal->mLines3D.push_back(DrawVertex3D(HApply(Vec3f(mInternal->mLines2D[i].mCoord * aspect, 0.0f), mTransform3D), mInternal->mLines2D[i].mColour));

    for (int i = mInternal->mBeginTris2D; i < (int) mInternal->mTris2D.size(); i++)
        mInternal->mTris3D.push_back(DrawVertex3D(HApply(Vec3f(mInternal->mTris2D[i].mCoord * aspect, 0.0f), mTransform3D), mInternal->mTris2D[i].mColour));

    for (int i = mInternal->mBeginText2D; i < (int) mInternal->mText2D.size(); i++)
    {
        mInternal->mText3D.push_back(mInternal->mText2D[i]);
        Vec2f c = mInternal->mText2D[i].mCoord;
        Vec3f p = HApply(Vec3f(c * aspect, 0.0f), mTransform3D);

        const Mat4f& toClip = mWorldToClip;
        Vec2f sp = p.x * toClip.x.xy + p.y * toClip.y.xy + p.z * toClip.z.xy + toClip.w.xy;
        sp /=      p.x * toClip.x.w  + p.y * toClip.y.w  + p.z * toClip.z.w  + toClip.w.w ;

        mInternal->mText3D.back().mCoord = sp;
    }

    mInternal->mLines2D.resize(mInternal->mBeginLines2D);
    mInternal->mTris2D .resize(mInternal->mBeginTris2D );
    mInternal->mText2D .resize(mInternal->mBeginText2D );

    mInternal->mBeginLines2D = -1;
    mInternal->mBeginTris2D  = -1;
    mInternal->mBeginText2D  = -1;
}

// --- Queries -----------------------------------------------------------------

Vec3f Draw::Colour() const
{
    return mInternal->mRGB;
}

float Draw::Alpha() const
{
    return mInternal->mAlpha;
}

Vec2f Draw::TextSize(const char* s) const
{
    float w = 0.0f;

    if (!mInternal->mGlyphs.empty())
        while (*s)
        {
            int gi = *s++ - mInternal->mFirstGlyph;
            if (gi < 0 || gi >= mInternal->mGlyphCount)
                gi = mInternal->mInvalidGlyph;

            w += mInternal->mGlyphs[gi].w;
        }
    else
        w = strlen(s) * mInternal->mMonoWidth;

    return Vec2f(w, mInternal->mLineHeight);
}

float Draw::TextHeight() const
{
    return mInternal->mLineHeight;
}

Vec2f Draw::FindScreenCoords(Vec3f p) const
{
    return ::FindScreenCoords(HApply(p, mTransform3D), mWorldToClip, mScreenSize);
}

void Draw::Clear()
{
    mInternal->mLines2D.clear();
    mInternal->mTris2D.clear();
    mInternal->mText2D.clear();

    mInternal->mLines3D.clear();
    mInternal->mTris3D.clear();
    mInternal->mText3D.clear();

    mInternal->mTextInfo2D.clear();
    mInternal->mTextInfo3D.clear();
    mInternal->mTextChars.clear();

    mTransformStack2D.clear();
    mTransformStack3D.clear();

    Reset();
}

int Draw::FindLOD2(float r) const
{
    int lod = mInternal->mLOD;

    if (lod < 0)
    {
        const Mat3f& M = mTransform2D;
        Vec2f scale = r * Vec2f(len(M.x.xy), len(M.y.xy));

        float ls = 0.5f * (scale.x + scale.y);

        lod = kMaxTess - logf(1 + ls) / logf(mInternal->mLODScale);

        if (lod < 0)
            lod = 0;
    }

    return lod;
}

int Draw::FindLOD3(Vec3f p, float r) const
{
    int lod = mInternal->mLOD;

    if (lod < 0)
    {
        const Vec2f& ss = mScreenSize;

    #ifdef REFERENCE
        // Full-fat jacobian
        const Mat4f& M = ModelToClip();

        Vec3f m0(M.x.x, M.y.x, M.z.x);
        Vec3f m1(M.x.y, M.y.y, M.z.y);
        Vec3f m3(M.x.w, M.y.w, M.z.w);

        float cx = dot(m0, p) + M.w.x;
        float cy = dot(m1, p) + M.w.y;
        float cw = dot(m3, p) + M.w.w;

        Vec3f J_x = (m0 * cw - cx * m3) / sqr(cw);     // ∂cx/∂p
        Vec3f J_y = (m1 * cw - cy * m3) / sqr(cw);     // ∂cy/∂p

        float ls = ss.x * sum(J_x) + ss.y * sum(J_y);
        ls *= 1.0f / 6.0f;
    #else
        // Assume p_xy=0, pull scales from individual matrices.
        float mx = sqrtf(sqrlen(mTransform3D.x.xyz) * sqrlen(mWorldToClip.x.xyz));
        float my = sqrtf(sqrlen(mTransform3D.y.xyz) * sqrlen(mWorldToClip.y.xyz));

        Vec3f wp;
        wp  = p.x * mTransform3D.x.xyz;
        wp += p.y * mTransform3D.y.xyz;
        wp += p.z * mTransform3D.z.xyz;
        wp +=       mTransform3D.w.xyz;

        float cw = wp.x * mWorldToClip.x.w
                 + wp.y * mWorldToClip.y.w
                 + wp.z * mWorldToClip.z.w
                 +        mWorldToClip.w.w
        ;

        float ls = 0.5f * (ss.x * mx + ss.y * my) / cw;
    #endif

        lod = kMaxTess - logf(1 + r * ls) / logf(mInternal->mLODScale);

        if (lod < 0)
            lod = 0;
    }

    return lod;
}

void Draw::SetRenderOptions(DrawRenderOptionSet options)
{
    mInternal->mOptions = options;
}

void Draw::SetFontMonoSpaced(float w, float h)
{
    mInternal->mGlyphCount = 0;
    mInternal->mGlyphs.clear();
    mInternal->mLineHeight = h;
    mInternal->mMonoWidth = w;
}

void Draw::SetFontTable(float height, int first, int count, int invalid, const DrawGlyph glyphs[])
{
    mInternal->mFirstGlyph = first;
    mInternal->mGlyphCount = count;
    mInternal->mInvalidGlyph = invalid;
    mInternal->mGlyphs.assign(glyphs, glyphs + count);
    mInternal->mLineHeight = height;
    mInternal->mMonoWidth = glyphs[invalid].w;
}

bool Draw::RenderData(DrawRenderData renderData, int* count, int* stride, const uint8_t** data) const
{
    switch (renderData)
    {
    case kDrawLines2D:
        *count  =  size_i(mInternal->mLines2D);
        *stride = sizeof(DrawVertex2D);
        *data   = (const uint8_t*) mInternal->mLines2D.data();
        return    !mInternal->mLines2D.empty();
    case kDrawTris2D:
        *count  =  size_i(mInternal->mTris2D);
        *stride = sizeof(DrawVertex2D);
        *data   = (const uint8_t*) mInternal->mTris2D.data();
        return    !mInternal->mTris2D.empty();
    case kDrawText2D:
        *count  =  size_i(mInternal->mText2D);
        *stride = sizeof(DrawVertexText2D);
        *data   = (const uint8_t*) mInternal->mText2D.data();
        return    !mInternal->mText2D.empty();
    case kDrawLines3D:
        *count  =  size_i(mInternal->mLines3D);
        *stride = sizeof(DrawVertex3D);
        *data   = (const uint8_t*) mInternal->mLines3D.data();
        return    !mInternal->mLines3D.empty();
    case kDrawTris3D:
        *count  =  size_i(mInternal->mTris3D);
        *stride = sizeof(DrawVertex3D);
        *data   = (const uint8_t*) mInternal->mTris3D.data();
        return    !mInternal->mTris3D.empty();
    case kDrawText3D:
        *count  =  size_i(mInternal->mText3D);
        *stride = sizeof(DrawVertexText2D);
        *data   = (const uint8_t*) mInternal->mText3D.data();
        return    !mInternal->mText3D.empty();

    case kDrawTextInfo3D:
        *count  = size_i(mInternal->mTextInfo3D);
        *stride = sizeof(DrawTextInfo);
        *data   = (const uint8_t*) mInternal->mTextInfo3D.data();
        return  !mInternal->mTextInfo3D.empty();
    case kDrawTextInfo2D:
        *count  = size_i(mInternal->mTextInfo2D);
        *stride = sizeof(DrawTextInfo);
        *data   = (const uint8_t*) mInternal->mTextInfo2D.data();
        return  !mInternal->mTextInfo2D.empty();
    case kDrawTextData:
        if (count) // often don't care about this for the text buffer
            *count  = size_i(mInternal->mTextChars);
        if (stride)
            *stride = sizeof(char);
        *data   = (uint8_t*) mInternal->mTextChars.data();
        return  !mInternal->mTextChars.empty();

    default:
        break;
    }

    return false;
}

// SVG support, as a non-graphics-API-dependent example

namespace
{
    void HApplyScreenSpaceR(Vec2f ss, Mat4f& M)
    {
        ss *= 0.5f;

        M.x.x = ss.x * (M.x.x + M.x.w); M.x.y = ss.y * (-M.x.y + M.x.w);
        M.y.x = ss.x * (M.y.x + M.y.w); M.y.y = ss.y * (-M.y.y + M.y.w);
        M.z.x = ss.x * (M.z.x + M.z.w); M.z.y = ss.y * (-M.z.y + M.z.w);
        M.w.x = ss.x * (M.w.x + M.w.w); M.w.y = ss.y * (-M.w.y + M.w.w);
    }
}

void DD::RenderSVG(Draw* dd, FILE* svgFile)
{
    Vec2f ss = dd->ScreenSize();
    Vec2f ssm(ss.x * 0.5f, -ss.y * 0.5f);
    Vec2f sso(ss * 0.5f);
    float fh = dd->TextHeight() * 0.9f;  // fudge factor for line vs font height

    fprintf(svgFile, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%g\" height=\"%g\">\n", ss.x, ss.y);

    const int kItemsPerLine = 16;
    int count = 0;
    int stride = 0;
    const uint8_t* data = nullptr;

    if (dd->RenderData(kDrawTris3D, &count, &stride, &data))
    {
        HL_ASSERT(count > 0);

        DrawVertex3D* vertices = (DrawVertex3D*) data;
        Mat4f worldToScreen = dd->WorldToClip();
        HApplyScreenSpaceR(ss, worldToScreen);

        // Use path to avoid internal anti-aliased edge issues on WebKit
        fprintf(svgFile, "<path d=\"");
        RGBA8 c = vertices[0].mColour;
        int items = 0;

        for (int i = 0; i < count; i += 3)
        {
            Vec3f v0 = HProj(vertices[i + 0].mPosition, worldToScreen);
            Vec3f v1 = HProj(vertices[i + 1].mPosition, worldToScreen);
            Vec3f v2 = HProj(vertices[i + 2].mPosition, worldToScreen);

            // due to SVG winding rules, must pre-cull back faces
            if (dot(cross(v1.xy - v0.xy), v2.xy - v0.xy) > 0)
                continue;

            if (c != vertices[i].mColour)
            {
                fprintf(svgFile, "\" fill=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
                fprintf(svgFile, "<path d=\"");
                c = vertices[i].mColour;
                items = 0;
            }

            fprintf(svgFile, "M%g,%g L%g,%g L%g,%g Z ", v0.x, v0.y, v1.x, v1.y, v2.x, v2.y);

            if (++items == kItemsPerLine)
            {
                fprintf(svgFile, "\n");
                items = 0;
            }
        }

        fprintf(svgFile, "\" fill=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
    }

    if (dd->RenderData(kDrawLines3D, &count, &stride, &data))
    {
        DrawVertex3D* vertices = (DrawVertex3D*) data;
        Mat4f worldToScreen = dd->WorldToClip();
        HApplyScreenSpaceR(ss, worldToScreen);

        fprintf(svgFile, "<g stroke-width=\"1\">\n");
        fprintf(svgFile, "<path d=\"");
        RGBA8 c = vertices[0].mColour;
        int items = 0;

        for (int i = 0; i < count; i += 2)
        {
            Vec3f v0 = HProj(vertices[i + 0].mPosition, worldToScreen);
            Vec3f v1 = HProj(vertices[i + 1].mPosition, worldToScreen);

            if (c != vertices[i].mColour)
            {
                fprintf(svgFile, "Z\" stroke=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
                fprintf(svgFile, "<path d=\"");
                c = vertices[i].mColour;
                items = 0;
            }

            fprintf(svgFile, "M%g %g L%g %g ", v0.x, v0.y, v1.x, v1.y);

            if (++items == kItemsPerLine)
            {
                fprintf(svgFile, "\n");
                items = 0;
            }
        }

        fprintf(svgFile, "Z\" stroke=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
        fprintf(svgFile, "</g>\n");
    }

    if (dd->RenderData(kDrawTextInfo3D, &count, &stride, &data))
    {
        const DrawTextInfo* textInfo = (const DrawTextInfo*) data;

        const char* textData;
        dd->RenderData(kDrawTextData, nullptr, nullptr, (const uint8_t**) &textData);

        fprintf(svgFile, "<text font-family=\"monospace\" font-size=\"%.1fpx\">\n", fh);
        Vec2f sst(sso.x, sso.y + fh);  // SVG text goes up from location rather than down.

        for (int i = 0; i < count; i++)
        {
            const char* text = textData + textInfo[i].offset;
            Vec2f v = textInfo[i].coord * ssm + sst;
            RGBA8 c = textInfo[i].colour;

            fprintf(svgFile, "<tspan x=\"%.2f\" y=\"%.2f\" fill=\"#%02x%02x%02x%02x\">%s</tspan>\n",
                v.x, v.y,
                c.r, c.g, c.b, c.a,
                text
            );
        }

        fprintf(svgFile, "</text>\n");
    }

    // 2D

    if (dd->RenderData(kDrawTris2D, &count, &stride, &data))
    {
        DrawVertex2D* vertices = (DrawVertex2D*) data;

        fprintf(svgFile, "<path d=\"");
        RGBA8 c = vertices[0].mColour;
        int items = 0;

        for (int i = 0; i < count; i += 3)
        {
            Vec2f v0 = vertices[i + 0].mCoord * ssm + sso;
            Vec2f v1 = vertices[i + 1].mCoord * ssm + sso;
            Vec2f v2 = vertices[i + 2].mCoord * ssm + sso;

            if (c.u32 != vertices[i].mColour.u32)
            {
                fprintf(svgFile, "Z\" fill=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
                fprintf(svgFile, "<path d=\"");
                c = vertices[i].mColour;
            }

            // manually reverse to simulate cull=none
            if (dot(cross(v1 - v0), v2 - v0) > 0)
                fprintf(svgFile, "M%g,%g L%g,%g L%g,%g", v0.x, v0.y, v2.x, v2.y, v1.x, v1.y);
            else
                fprintf(svgFile, "M%g,%g L%g,%g L%g,%g", v0.x, v0.y, v1.x, v1.y, v2.x, v2.y);

            if (++items == kItemsPerLine)
            {
                fprintf(svgFile, "\n");
                items = 0;
            }
        }

        fprintf(svgFile, "Z\" fill=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
    }

    if (dd->RenderData(kDrawLines2D, &count, &stride, &data))
    {
        DrawVertex2D* vertices = (DrawVertex2D*) data;
        fprintf(svgFile, "<g stroke-width=\"1\">\n");

        fprintf(svgFile, "<path d=\"");
        RGBA8 c = vertices[0].mColour;
        int items = 0;

        for (int i = 0; i < count; i += 2)
        {
            Vec2f v0 = vertices[i + 0].mCoord * ssm + sso;
            Vec2f v1 = vertices[i + 1].mCoord * ssm + sso;

            if (c != vertices[i].mColour)
            {
                fprintf(svgFile, "Z\" stroke=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
                fprintf(svgFile, "<path d=\"");
                c = vertices[i].mColour;
                items = 0;
            }

            fprintf(svgFile, "M%g %g L%g %g ",
                v0.x, v0.y,
                v1.x, v1.y
            );

            if (++items == kItemsPerLine)
            {
                fprintf(svgFile, "\n");
                items = 0;
            }
        }

        fprintf(svgFile, "Z\" stroke=\"#%02x%02x%02x%02x\"/>\n", c.r, c.g, c.b, c.a);
        fprintf(svgFile, "</g>\n");
    }

    if (dd->RenderData(kDrawTextInfo2D, &count, &stride, &data))
    {
        const DrawTextInfo* textInfo = (const DrawTextInfo*) data;

        const char* textData;
        dd->RenderData(kDrawTextData, nullptr, nullptr, (const uint8_t**) &textData);

        fprintf(svgFile, "<text font-family=\"monospace\" font-size=\"%.1fpx\">\n", fh);
        Vec2f sst(sso.x, sso.y + fh);  // SVG text goes up from location rather than down.

        for (int i = 0; i < count; i++)
        {
            const char* text = textData + textInfo[i].offset;
            Vec2f v = textInfo[i].coord * ssm + sst;
            RGBA8 c = textInfo[i].colour;

            fprintf(svgFile, "<tspan x=\"%.0f\" y=\"%.0f\" fill=\"#%02x%02x%02x%02x\">%s</tspan>\n",
                v.x, v.y,
                c.r, c.g, c.b, c.a,
                text
            );
        }

        fprintf(svgFile, "</text>\n");
    }

    fprintf(svgFile, "</svg>\n");
}
