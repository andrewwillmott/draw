//
// Colour.cpp
//
// Definitions and classes for handling colours
//
// Andrew Willmott
//

#include "Colour.hpp"

using namespace DD;

// Utilities

Vec3f DD::HSVColour(float hue, float saturation, float value)
// Convert HSV to RGB...
{
    hue -= 360.0f * floorf(hue / 360.0f);   // wrap

    int   face0 = (int) floorf(hue / 120.0f);
    float d = (hue - 120.0f * face0) / 60.0f - 1.0f;

    HL_ASSERT(face0 >= 0 && face0 < 3);
    HL_ASSERT(d >= -1.0f && d < 1.0f);

    int face1 = (face0 + 1) % 3;
    int face2 = (face0 + 2) % 3;

    Vec3f result;

    d *= saturation;

    if (d < 0.0f)
    {
        // ramp next component up while holding this one
        result[face0] = value;
        result[face1] = value * (1.0f + d);
    }
    else
    {
        // ramp current component down while holding the next
        result[face0] = value * (1.0f - d);
        result[face1] = value;
    }

    result[face2] = value * (1.0f - saturation);

    return result;
}

Vec3f DD::HueColour(float hue)
// Convert hue to RGB...
{
    hue -= 360.0f * floorf(hue / 360.0f);   // wrap

    int face0 = (int) floorf(hue / 120.0f);
    int face1 = (face0 + 1) % 3;
    int face2 = (face0 + 2) % 3;

    float d = (hue - 120.0f * face0) / 60.0f - 1.0f;

    HL_ASSERT(face0 >= 0 && face0 < 3);
    HL_ASSERT(d >= -1.0f && d < 1.0f);

    Vec3f result;

    if (d < 0.0f)
    {
        // ramp next component up while holding this one
        result[face0] = 1.0f;
        result[face1] = (1.0f + d);
    }
    else
    {
        // ramp current component down while holding the next
        result[face0] = (1.0f - d);
        result[face1] = 1.0f;
    }

    result[face2] = 0.0f;

    return result;
}

namespace
{
    inline float Halton2(uint32_t a)
    {
        uint32_t b;

        b = ((a & 0x55555555) << 1)  | ((a & 0xAAAAAAAA) >> 1);
        a = ((b & 0x33333333) << 2)  | ((b & 0xCCCCCCCC) >> 2);
        b = ((a & 0x0F0F0F0F) << 4)  | ((a & 0xF0F0F0F0) >> 4);
        a = ((b & 0x00FF00FF) << 8)  | ((b & 0xFF00FF00) >> 8);
        b = ((a             ) << 16) | ((a             ) >> 16);

        union
        {
            uint32_t ru;
            float rf;
        } result;

        result.ru = 0x3f800000 | (b >> 9);
        return result.rf - 1.0f;
    }
}

Vec3f DD::LabelColour(int i, float saturation, float value)
{
    return HSVColour(Halton2(i) * 360.0f, saturation, value);
}

Vec3f DD::LabelColour(int i)
{
    return HueColour(Halton2(i) * 360.0f);
}

float DD::LabelFloat(int i)
{
    return Halton2(i);
}
