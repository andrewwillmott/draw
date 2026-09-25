//
// Colour.hpp
//
// Definitions and classes for handling colours
//
// Andrew Willmott
//

#ifndef HL_COLOUR_H
#define HL_COLOUR_H

#include "Defs.hpp"
#include "VL234f.hpp"

namespace DD
{
    typedef Vec3f Colour;
    typedef Vec4f ColourAlpha;

    // --- Packed Colours ------------------------------------------------------

    struct RGBA8
    {
        union
        {
            struct
            {
                uint8_t r;
                uint8_t g;
                uint8_t b;
                uint8_t a;
            };
            uint8_t  c[4];
            uint32_t u32;
        };

        bool operator==(const RGBA8& rgba) const { return u32 == rgba.u32; }
        bool operator!=(const RGBA8& rgba) const { return u32 != rgba.u32; }
    };


    // --- Useful colour constants ------------------------------------------------

    // RGB Constants. See note in .cpp

    const Colour kColourBlack(0.0f);
    const Colour kColourWhite(1.0f);

    const Colour kColourGrey  (0.50f);
    const Colour kColourGrey05(0.05f);
    const Colour kColourGrey10(0.10f);
    const Colour kColourGrey25(0.25f);
    const Colour kColourGrey50(0.50f);
    const Colour kColourGrey75(0.75f);
    const Colour kColourGrey90(0.90f);
    const Colour kColourGrey95(0.95f);

    const Colour kColourRed   (1.0f, 0.0f, 0.0f);
    const Colour kColourOrange(1.0f, 0.5f, 0.0f);
    const Colour kColourYellow(1.0f, 1.0f, 0.0f);
    const Colour kColourLime  (0.5f, 1.0f, 0.0f);
    const Colour kColourGreen (0.0f, 1.0f, 0.0f);
    const Colour kColourCyan  (0.0f, 1.0f, 1.0f);
    const Colour kColourBlue  (0.0f, 0.0f, 1.0f);
    const Colour kColourAzure (0.0f, 0.5f, 1.0f);
    const Colour kColourPurple(1.0f, 0.0f, 1.0f);

    const ColourAlpha kColourBlackA0(0.0f, 0.0f, 0.0f, 0.0f);
    const ColourAlpha kColourBlackA1(0.0f, 0.0f, 0.0f, 1.0f);
    const ColourAlpha kColourWhiteA1(1.0f, 1.0f, 1.0f, 1.0f);

    const ColourAlpha kColourRedA1   (1.0f, 0.0f, 0.0f, 1.0f);
    const ColourAlpha kColourOrangeA1(1.0f, 0.5f, 0.0f, 1.0f);
    const ColourAlpha kColourYellowA1(1.0f, 1.0f, 0.0f, 1.0f);
    const ColourAlpha kColourGreenA1 (0.0f, 1.0f, 0.0f, 1.0f);
    const ColourAlpha kColourCyanA1  (0.0f, 1.0f, 1.0f, 1.0f);
    const ColourAlpha kColourBlueA1  (0.0f, 0.0f, 1.0f, 1.0f);
    const ColourAlpha kColourPurpleA1(1.0f, 0.0f, 1.0f, 1.0f);

    constexpr RGBA8 kRGBA8BlackA1 = { { {   0,   0,   0, 255 } } };
    constexpr RGBA8 kRGBA8WhiteA1 = { { { 255, 255, 255, 255 } } };
    constexpr RGBA8 kRGBA8BlackA0 = { { {   0,   0,   0,   0 } } };

    // HSV constants
    constexpr float kHueRed       =    0;
    constexpr float kHueOrange    =   30;
    constexpr float kHueYellow    =   60;
    constexpr float kHueLime      =   90;
    constexpr float kHueGreen     =  120;
    constexpr float kHueTurquoise =  150;
    constexpr float kHueCyan      =  180;
    constexpr float kHueAzure     =  210;
    constexpr float kHueBlue      =  240;
    constexpr float kHueViolet    =  270;
    constexpr float kHuePurple    =  300;
    constexpr float kHueMagenta   =  300;
    constexpr float kHueRose      =  330;
    constexpr float kHueCrimson   =  330;


    // --- Colour spaces -------------------------------------------------------

    Colour HSVColour  (float hue, float saturation, float value);
    Colour HueColour  (float hue);   // Full saturation/value for convenience

    Colour LabelColour(int i, float saturation, float value);  // Returns successive colours that are well separated from each other.
    Colour LabelColour(int i);                                 // Full saturation/value for convenience

    float  LabelFloat (int i);                                 // Returns successive values in [0, 1] that are well separated.
    float  LabelFloat (int i, float min, float max);           // Returns successive values in [min, max] that are well separated.

    // --- Conversions ---------------------------------------------------------

    uint8_t     ToU8      (float f);       // Standard linear [0, 1] float -> 8-bit, with clamping

    RGBA8       ToRGBA8   (Colour      c);
    RGBA8       ToRGBA8   (ColourAlpha c);
}


// --- inlines ----------------------------------------------------------------

inline float DD::LabelFloat (int i, float min, float max)
{
    return LabelFloat(i) * (max - min) + min;
}

inline uint8_t DD::ToU8(float f)
{
    if (f <= 0.0f)
        return 0;
    if (f >= 1.0f)
        return 255;

    return uint8_t(rintf(f * 255.0f));
}

inline DD::RGBA8 DD::ToRGBA8(Colour c)
{
    RGBA8 result;

    result.r = ToU8(c.x);
    result.g = ToU8(c.y);
    result.b = ToU8(c.z);
    result.a = 255;

    return result;
}

inline DD::RGBA8 DD::ToRGBA8(ColourAlpha c)
{
    RGBA8 result;

    result.r = ToU8(c.x);
    result.g = ToU8(c.y);
    result.b = ToU8(c.z);
    result.a = ToU8(c.w);

    return result;
}

#endif
