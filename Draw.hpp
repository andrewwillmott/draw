//
// Draw.hpp
//
// Simple 2D/3D drawing API intended for development/debug use
//
// Andrew Willmott
//

#ifndef DD_DRAW_H
#define DD_DRAW_H

#include "Colour.hpp"
#include "VL234f.hpp"

#ifdef HL_DEFS_H
    #include "Base/Array.hpp"
    #include "Base/String.hpp"
#endif

namespace DD
{
    class Draw;

    // --- Draw Utilities ------------------------------------------------------

    void SetColour     (Draw* dd, float r, float g, float b);  // Set RGB colour
    void SetColour     (Draw* dd, Vec3f c);           // Set RGB colour
    void SetHue        (Draw* dd, float hueDegrees);  // Set fully saturated colour according to 'hue', 0 = red, 120 = green, 240 = blue.
    void SetHSV        (Draw* dd, Vec3f hsv);         // Set colour as hue/saturation/value.
    void SetLabelColour(Draw* dd, int i);             // Set a colour according to 'i', where successive colours are well separated from each other.

    void SetGrey       (Draw* dd, float grey);        // Set grey shade, 0 = black, 1 = white.
    void SetLabelGrey  (Draw* dd, int i);             // Set a grey level according to 'i', where successive levels are well separated from each other.

    void SetAlpha      (Draw* dd, float alpha);       // Set alpha independently of colour
    void SetColourAlpha(Draw* dd, float r, float g, float b, float a);  // Set both together
    void SetColourAlpha(Draw* dd, Vec4f ca);          // Set both together

    // 2D drawing, coordinates are in screen-space pixels.
    void DrawLine      (Draw* dd, float x1, float y1, float x2, float y2);           // Draw line
    void FillLine      (Draw* dd, float x1, float y1, float x2, float y2, float w);  // Draw filled line with thickness 'w'
    void DrawLine      (Draw* dd, Vec2f from, Vec2f to);                             // Draw line
    void FillLine      (Draw* dd, Vec2f from, Vec2f to, float w);                    // Draw filled line with thickness 'w'

    void DrawLineStrip (Draw* dd, int count, const Vec2f coords[]);                  // Draw lines between each successive coord
    void FillLineStrip (Draw* dd, int count, const Vec2f coords[], float w);         // Fill lines between each successive coord with thickness 'w'
    void DrawLineLoop  (Draw* dd, int count, const Vec2f coords[]);                  // As DrawLineStrip but last point connects back to first
    void FillLineLoop  (Draw* dd, int count, const Vec2f coords[], float w);         // As FillLineStrip but last point connects back to first

    void DrawSquare    (Draw* dd, Vec2f p, float size);  // Draw square covering p +- size
    void FillSquare    (Draw* dd, Vec2f p, float size);  // Fill square covering p +- size
    void DrawRect      (Draw* dd, float x1, float y1, float x2, float y2);  // Draw axis-aligned rect from (x1,y1) to (x2,y2)
    void FillRect      (Draw* dd, float x1, float y1, float x2, float y2);  // Fill axis-aligned rect from (x1,y1) to (x2,y2)
    void DrawRect      (Draw* dd, Vec2f min, Vec2f max);  // Draw axis-aligned rect from 'min' to 'max'
    void FillRect      (Draw* dd, Vec2f min, Vec2f max);  // Fill axis-aligned rect from 'min' to 'max'
    void DrawRect      (Draw* dd, const Vec2f c[4]);      // Draw arbitrary quad given corners in 'c'
    void FillRect      (Draw* dd, const Vec2f c[4]);      // Fill arbitrary quad given corners in 'c'

    void DrawTriangle  (Draw* dd, Vec2f p0, Vec2f p1, Vec2f p2);  // Draw triangle with vertices p0, p1, p2
    void FillTriangle  (Draw* dd, Vec2f p0, Vec2f p1, Vec2f p2);  // Fill triangle with vertices p0, p1, p2
    void DrawTriangle  (Draw* dd, Vec2f p0, Colour c0, Vec2f p1, Colour c1, Vec2f p2, Colour c2);  // Draw triangle with per-vertex colours
    void FillTriangle  (Draw* dd, Vec2f p0, Colour c0, Vec2f p1, Colour c1, Vec2f p2, Colour c2);  // Fill triangle with per-vertex colours, interpolated across the face

    void DrawCircle    (Draw* dd, float x1, float y1, float r);           // Draw a circle with radius 'r'
    void FillCircle    (Draw* dd, float x1, float y1, float r);           // Fill a circle with radius 'r'
    void DrawRing      (Draw* dd, float x1, float y1, float r, float w);  // Draw a ring with radius 'r', width 'w'
    void FillRing      (Draw* dd, float x1, float y1, float r, float w);  // Fill a ring with radius 'r', width 'w'
    void DrawCircle    (Draw* dd, Vec2f origin,       float r);           // Draw a circle with radius 'r'
    void FillCircle    (Draw* dd, Vec2f origin,       float r);           // Fill a circle with radius 'r'
    void DrawRing      (Draw* dd, Vec2f origin,       float r, float w);  // Draw a ring with radius 'r', width 'w'
    void FillRing      (Draw* dd, Vec2f origin,       float r, float w);  // Fill a ring with radius 'r', width 'w'

    void DrawAxes      (Draw* dd, Vec2f p, float size = 1.0f);                // Draw X/Y/Z = R/G/B axes at 'p', axis length given by 'size'
    void DrawGrid      (Draw* dd, Vec2f p, int nx, int ny, float cw = 1.0f);  // Draw 'nx' x 'ny' grid at 'p', with given cell width 'cw'

    extern const float kFAHShape;  // arrow head length relative to base
    extern const Vec3f kFAShape;   // shaft, arrow base, arrow length
    extern const Vec3f kFLAShape;  // line, arrow base, arrow length

    void FillArrowHead(Draw* dd, Vec2f p, Vec2f d, float size, float ss = kFAHShape);  // Fill head of arrow starting at p, pointing towards d
    void FillArrow    (Draw* dd, Vec2f p, Vec2f d, float size, Vec3f ss = kFAShape);   // Fill arrow (head + shaft) centred on p, pointing towards d
    void FillLineArrow(Draw* dd, Vec2f p, Vec2f q, float size, Vec3f ss = kFLAShape);  // Draw arrow between p and q.

    // Transform stack
    void SetTransform  (Draw* dd, const Mat3f& xform);  // Set given 2D transform
    void PushTransform2(Draw* dd);                      // Push current 2D transform
    void PopTransform2 (Draw* dd);                      // Pop last 2D transform
    void PushTransform (Draw* dd, const Mat3f& xform);  // Push current transform and prepend 'xform'
    void PopTransform  (Draw* dd, const Mat3f&);        // Pop given transform, typed/checked alternative to PopTransform2

    void PushPlotTransform    (Draw* dd, float pad = 0.0f, float s = 1.0f, Vec2f offset = vl_0); // pushes a transform that maps [-s,+s]^2 to a square in the centre of the screen, with the given padding from the edges.
    void PushPlotTransformUnit(Draw* dd, float pad = 0.0f, float s = 1.0f, Vec2f offset = vl_0); // pushes a transform that maps [0,s]^2 to a square in the centre of the screen, with the given padding from the edges.

    // Text
    Vec2f DrawText        (Draw* dd, float x, float y, const char* str);          // Draw text at x,y. -ve values reference other side of the screen. Returns size of 'str' in pixels.
    Vec2f DrawTextF       (Draw* dd, float x, float y, const char* format, ...);  // Format version of DrawText
    Vec2f DrawTextCentred (Draw* dd, float x, float y, const char* str);          // Draw text centred at x,y. -ve values reference other side of the screen. Returns size of 'str' in pixels.
    Vec2f DrawTextCentredF(Draw* dd, float x, float y, const char* format, ...);  // Format version of DrawTextCentred

    Vec2f DrawText        (Draw* dd, Vec2f c, const char* str);                   // Draw text at 'c'. Returns size of 'str' in pixels.
    Vec2f DrawTextF       (Draw* dd, Vec2f c, const char* format, ...);           // Format version of DrawText
    Vec2f DrawTextCentred (Draw* dd, Vec2f c, const char* str);                   // Draw text centred at 'c'. Returns size of 'str' in pixels.
    Vec2f DrawTextCentredF(Draw* dd, Vec2f c, const char* format, ...);           // Format version of DrawTextCentred

    // Variant with a separate screen-space offset 'o', useful when Transform2D is active
    Vec2f DrawText        (Draw* dd, Vec2f c, Vec2f o, const char* str);          // Draw text at 'c', with a screen-space offset of 'o'. Returns size of 'str' in pixels.
    Vec2f DrawTextF       (Draw* dd, Vec2f c, Vec2f o, const char* format, ...);  // Format version of DrawText
    Vec2f DrawTextCentred (Draw* dd, Vec2f c, Vec2f o, const char* str);          // Draws text centred on 'c', with a screen-space offset of 'o'. Returns size of 'str' in pixels.
    Vec2f DrawTextCentredF(Draw* dd, Vec2f c, Vec2f o, const char* format, ...);  // Format version of DrawTextCentre

    // 3D drawing: coordinates are in world space
    void DrawLine     (Draw* dd, float x1, float y1, float z1, float x2, float y2, float z2);           // Draw line from (x1,y1,z1) to (x2,y2,z2)
    void FillLine     (Draw* dd, float x1, float y1, float z1, float x2, float y2, float z2, float w);  // Draw filled line from (x1,y1,z1) to (x2,y2,z2) with thickness 'w'
    void DrawLine     (Draw* dd, Vec3f from, Vec3f to);                                       // Draw line
    void FillLine     (Draw* dd, Vec3f from, Vec3f to, float w, Vec3f up = vl_z);             // Draw filled line with thickness 'w', facing 'up'

    void DrawLineStrip(Draw* dd, int count, const Vec3f points[]);                            // Draw lines between each successive point
    void FillLineStrip(Draw* dd, int count, const Vec3f points[], float w, Vec3f up = vl_z);  // Draw filled lines of given thickness between each successive point, facing 'up'
    void DrawLineLoop (Draw* dd, int count, const Vec3f points[]);                            // As DrawLineStrip but closed loop
    void FillLineLoop (Draw* dd, int count, const Vec3f points[], float w, Vec3f up = vl_z);  // As FillLineStrip but last point connects back to first

    void DrawSquare   (Draw* dd, Vec3f p, float size);           // Draw square covering p +- size, facing +z
    void FillSquare   (Draw* dd, Vec3f p, float size);           // Fill square covering p +- size, facing +z
    void DrawRect     (Draw* dd, Vec3f p, Vec2f size);           // Draw rect centred at 'p' with given 'size', facing +z
    void FillRect     (Draw* dd, Vec3f p, Vec2f size);           // Fill rect centred at 'p' with given 'size', facing +z
    void DrawRect     (Draw* dd, const Vec3f c[4]);              // Draw arbitrary quad given corners in 'c'
    void FillRect     (Draw* dd, const Vec3f c[4]);              // Fill arbitrary quad given corners in 'c'

    void DrawTriangle (Draw* dd, Vec3f p0, Vec3f p1, Vec3f p2);  // Draw triangle with vertices p0, p1, p2
    void FillTriangle (Draw* dd, Vec3f p0, Vec3f p1, Vec3f p2);  // Fill triangle with vertices p0, p1, p2
    void DrawTriangle (Draw* dd, Vec3f p0, Colour c0, Vec3f p1, Colour c1, Vec3f p2, Colour c2); // Draw triangle with per-vertex colours
    void FillTriangle (Draw* dd, Vec3f p0, Colour c0, Vec3f p1, Colour c1, Vec3f p2, Colour c2); // Fill triangle with per-vertex colours, interpolated across the face

    void DrawCircle   (Draw* dd, Vec3f p, float r, Vec3f up = vl_z);           // Draw a circle with radius 'r', facing 'up'
    void FillCircle   (Draw* dd, Vec3f p, float r, Vec3f up = vl_z);           // Fill a circle with radius 'r', facing 'up'
    void DrawRing     (Draw* dd, Vec3f p, float r, float w, Vec3f up = vl_z);  // Draw a ring with radius 'r', width 'w', facing 'up'
    void FillRing     (Draw* dd, Vec3f p, float r, float w, Vec3f up = vl_z);  // Fill a ring with radius 'r', width 'w', facing 'up'

    void DrawAxes     (Draw* dd, Vec3f p, float size = 1.0f);                  // Draw X/Y/Z = R/G/B axes at 'p', axis length given by 'size'
    void DrawGrid     (Draw* dd, Vec3f p, int nx, int ny, float cw = 1.0f);    // Draw 'nx' x 'ny' grid at 'p', with given cell width 'cw'

    void FillArrowHead(Draw* dd, Vec3f p, Vec3f d, float size, Vec3f up = vl_z, float ss = kFAHShape);  // Fill head of arrow starting at p, pointing towards d
    void FillArrow    (Draw* dd, Vec3f p, Vec3f d, float size, Vec3f up = vl_z, Vec3f ss = kFAShape);   // Fill arrow (head + shaft) centred on p, pointing towards d
    void FillLineArrow(Draw* dd, Vec3f p, Vec3f q, float size, Vec3f up = vl_z, Vec3f ss = kFLAShape);  // Draw arrow between v0 and v1.

    // 3D entities
    void DrawCube     (Draw* dd, Vec3f p, float size);      // Draw cube covering p +- size
    void FillCube     (Draw* dd, Vec3f p, float size);      // Fill cube covering p +- size
    void DrawBox      (Draw* dd, Vec3f min, Vec3f max);     // Axis-aligned box drawing
    void FillBox      (Draw* dd, Vec3f min, Vec3f max);     // Fill axis-aligned box from 'min' to 'max'
    void DrawBox      (Draw* dd, const Vec3f c[8]);         // Draw arbitrary box given corners in 'c'. Expecting (x0,y0,z0), (x1,y0,z0), (x0,y1,z0) ...
    void FillBox      (Draw* dd, const Vec3f c[8]);         // Fill arbitrary box given corners in 'c'. Expecting (x0,y0,z0), (x1,y0,z0), (x0,y1,z0) ...

    void DrawSphere   (Draw* dd, Vec3f p, float r);                          // Draw wireframe sphere of radius 'r'
    void FillSphere   (Draw* dd, Vec3f p, float r);                          // Draw filled sphere of radius 'r'
    void DrawCone     (Draw* dd, Vec3f p, Vec3f up, float height, float r);  // Draw wireframe cone pointing along 'up' with the given height and base radius
    void FillCone     (Draw* dd, Vec3f p, Vec3f up, float height, float r);  // Draw filled cone pointing along 'up' with the given height and base radius
    void DrawCylinder (Draw* dd, Vec3f p, Vec3f up, float height, float r);  // Draw wireframe cylinder pointing along 'up' with the given height and radius
    void FillCylinder (Draw* dd, Vec3f p, Vec3f up, float height, float r);  // Draw filled cylinder pointing along 'up' with the given height and radius
    void DrawCapsule  (Draw* dd, Vec3f p, Vec3f up, float height, float r);  // Draw wireframe capsule pointing along 'up' with the given height and radius. The height includes the end-caps: if h < 2r then r is reduced to maintain a sphere.
    void FillCapsule  (Draw* dd, Vec3f p, Vec3f up, float height, float r);  // Draw filled capsule pointing along 'up' with the given height and radius.

    void DrawFrustum  (Draw* dd, const Mat4f& clipToWorld, Vec2f depthRange = {0, 1}, float zSign = -1);  // Outline the given frustum. clipToWorld operates on row vectors: p' = proj((p, 1) . clipToWorld).
    void FillFrustum  (Draw* dd, const Mat4f& clipToWorld, Vec2f depthRange = {0, 1}, float zSign = -1);  // Fill given frustum.

    // Transform stack
    void SetTransform  (Draw* dd, const Mat4f& xform);  // Set given 3D transform
    void PushTransform3(Draw* dd);                      // Push current 3D transform
    void PopTransform3 (Draw* dd);                      // Pop last 3D transform
    void PushTransform (Draw* dd, const Mat4f& xform);  // Push current transform and prepend 'xform'
    void PopTransform  (Draw* dd, const Mat4f&);        // Pop given transform, typed/checked alternative to PopTransform3

    // Text
    Vec2f DrawText        (Draw* dd, Vec3f p, Vec2f o, const char* str);          // Draw text starting at 'p', with a screen-space offset of 'o'. Returns size of 'str' in pixels.
    Vec2f DrawTextF       (Draw* dd, Vec3f p, Vec2f o, const char* format, ...);  // Format version of DrawText
    Vec2f DrawTextCentred (Draw* dd, Vec3f p, Vec2f o, const char* str);          // Draws text centred on 'p', with a screen-space offset of 'o'. Returns size of 'str' in pixels.
    Vec2f DrawTextCentredF(Draw* dd, Vec3f p, Vec2f o, const char* format, ...);  // Format version of DrawTextCentred


    // --- DrawTextRect -------------------------------------------------------

    class DrawTextRect
    // Helper class for assembling a run of debug text in a display box
    {
    public:
        DrawTextRect();
        DrawTextRect(const Vec4f& bgr, const Vec4f& fgr = vl_1);

        // Adding text
        DrawTextRect& Clear();                         // Clear back to empty rect
        DrawTextRect& SetColour(Vec3f c);              // Set colour for newly added text
        DrawTextRect& SetColour(Vec4f c);              // Set colour/alpha for newly added text

        DrawTextRect& Print (const char* s);           // Add given line to rect
        DrawTextRect& Printf(const char* format, ...); // Add given formatted line to rect

        void DrawText(Draw* draw, Vec2f c, Vec2f px = vl_0);  // 2D display
        void DrawText(Draw* draw, Vec3f p, Vec2f px = vl_0);  // 3D display anchored to some world point 'p'

        int  LineCount() const;  // Count of text lines currently in the pane
        bool IsEmpty() const;    // True if no lines have been added yet

        Vec2f RectSize(const Draw* debugDraw) const;  // Returns the current size of the rect, including padding

        // Parameters
        Vec4f mRectColour   = {vl_0, 1};  // Background rectangle colour
        Vec3f mBorderColour = Vec3f(-1);  // Border colour if specified
        float mBorderPad    = 0.0f;       // Space between text and rect border
        float mLinePad      = 0.0f;       // Space between lines
        bool  mUseTransform = false;      // Apply any 2D transform. Defaulted off as normally this is used for floating screen space labels.

    protected:
        Vec2f FindTextSize(const Draw* draw) const;  // Current text bounds
        void SplitLines();                // Process last-added line for lfs or crlfs.

        Vec4f         mTextColour = vl_1; // Current text colour
        Array<String> mLines;
        Array<Vec4f>  mColours;
    };


    // --- Draw ---------------------------------------------------------------

    // Below here is mostly implementation and backend render support, though
    // it's sometimes useful to call Draw methods directly for more advanced
    // behaviour

    typedef uint8_t DrawRenderOptionSet;
    enum DrawRenderOptions : DrawRenderOptionSet;
    enum DrawRenderData : int;
    struct DrawGlyph;
    struct DrawInternal;

    class Draw
    {
    public:
        Draw();
        Draw(int w, int h);
        ~Draw();

        void SetScreenSize(Vec2f ss);           // Set screen size for 2D mode
        void SetWorldToClip(const Mat4f& m);    // Set projection for 3D mode

        void Clear();                           // Call at the beginning of the frame/sim tick.
        void Reset();                           // Reset draw state back to default values
        void Push();                            // Push all colour + transform state
        void Pop();                             // Pop all colour + transform state

        // Colour/LOD
        void SetColour  (const Vec3f& rgb);     // Set current colour
        void SetAlpha   (float alpha);          // Independently set current alpha
        void SetAdditive(float amount);         // Set additive factor, usually 1 or 0. 1 = full additive, 0 = up alpha blending.
        int  SetLOD     (int lod);              // Set LOD for tesselated shapes (circles etc). 0 = full, 1 = half res, 2 = quarter res... -1 = auto

        void PushRenderState();                 // Push colour/alpha/additive/LOD state.
        void PopRenderState();                  // Pop colour state

        // 2D
        void DrawLines    (int numVerts, const Vec2f coords[], const Vec4f colours[] = 0);  // Positions are in pixels, 0 = top of screen
        void DrawLineStrip(int numVerts, const Vec2f coords[], const Vec4f colours[] = 0);  // Draw (p0, p1), (p1, p2), ...
        void DrawTriangles(int numVerts, const Vec2f coords[], const Vec4f colours[] = 0);

        Vec2f DrawText(Vec2f c, Vec2f so, const char* str);  // Draw the given text string. Position is in pixels, 0 = top of screen. Returns size of text.

        void SetTransform2D(const Mat3f& m);  // Set the given transform
        void PreTransform2D(const Mat3f& m);  // Prepend 'm' to the current transform.
        void ClearTransform2D();              // Clear to the identity transform

        void PushTransform2D();               // Push current transform on the stack
        void PopTransform2D();                // Pop last transform off the stack

        // 3D
        void DrawLines    (int numVerts, const Vec3f points[], const Vec4f colours[] = 0);
        void DrawLineStrip(int numVerts, const Vec3f points[], const Vec4f colours[] = 0);  // Draw (p0, p1), (p1, p2), ...
        void DrawTriangles(int numVerts, const Vec3f points[], const Vec4f colours[] = 0);

        Vec2f DrawText(Vec3f p, Vec2f so, const char* str); // Draw the given text string. Position is in world space with screen-space offset 'so'.

        void SetTransform3D(const Mat4f& m);  // Set the given transform
        void PreTransform3D(const Mat4f& m);  // Prepend 'm' to the current transform.
        void ClearTransform3D();              // Clear to the identity transform

        void PushTransform3D();               // Push current transform on the stack
        void PopTransform3D();                // Pop last transform off the stack

        void Begin2DAs3D();                   // 2D draw calls will be treated as 3D with a z value of 0 until End2DAs3D is called.
        void End2DAs3D();                     // End the 2D as 3D mode.

        // Queries
        Vec3f Colour() const;                   // Returns currently set colour
        float Alpha() const;                    // Returns currently set alpha

        Vec2f ScreenSize() const;               // Returns screen size in pixels
        Vec2f FindScreenCoords(Vec3f p) const;  // Returns screen coords of 3D model-space location.

        Vec2f TextSize(const char* s) const;    // Returns text width x height in pixels
        float TextHeight() const;               // Returns current line height

        const Mat3f& Transform2D() const;       // Returns current 2D transform
        const Mat4f& Transform3D() const;       // Returns current 3D transform

        const Mat4f& WorldToClip() const;       // Returns current 3D world-to-clip transform
              Mat4f  ModelToClip() const;       // Returns current 3D model-to-clip transform

        Vec3f Facing() const;                   // In 3D, return a vector facing the camera.

        bool Has2DTransform() const;            // True if the 2D transform stack is in use. Used to check if we can assume we're in screen space.

        int FindLOD2(float r) const;            // Return 2D LOD factor, handling automatic selection if necessary
        int FindLOD3(Vec3f p, float r) const;   // Return 3D LOD factor, handling automatic selection if necessary

        // Render
        void SetRenderOptions(DrawRenderOptionSet options);

        void SetFontMonoSpaced(float width, float height);  // Sets up monospaced glyph output -- uv.x will contain c, which you must use for lookup in your text shader
        void SetFontTable     (float height, int first, int count, int invalid, const DrawGlyph glyphs[]);  // Sets up a full font table, you should be able to render the resulting quads directly with the corresponding texture sheet.

        bool RenderData(DrawRenderData renderData, int* count, int* stride, const uint8_t** data) const;  // Returns count/data for given render data type

    protected:
        Vec2f        mScreenSize         = vl_0;
        Vec2f        mInvScreenSize      = vl_0;
        Mat3f        mTransform2D        = vl_I;
        Array<Mat3f> mTransformStack2D;
        Mat4f        mTransform3D        = vl_I;
        Array<Mat4f> mTransformStack3D;
        Mat4f        mWorldToClip        = vl_I;

        DrawInternal* mInternal = 0;

    public:
        String mScratchString;  // shared scratch for anything that needs string formatting.
    };


    // --- Rendering definitions ----------------------------------------------

    enum DrawRenderOptions : DrawRenderOptionSet
    {
        kDrawRenderTextTris      = 0x01,     // Emit triangle pairs rather than quads for text glyphs
        kDrawRenderNoPremulAlpha = 0x02,     // Only unassociated alpha blending is available. Disables SetAdditive.

        kDrawRenderOptionDefaults = 0
    };

    enum DrawRenderData : int
    {   // Listed in standard draw order
        kDrawTris3D,      // { float pos[3]; uint8_t colour[4]; }
        kDrawLines3D,     // { float pos[3]; uint8_t colour[4]; }
        kDrawText3D,      // { float pos[2]; float uv[2]; uint8_t colour[4]; }
        kDrawTris2D,      // { float pos[2]; uint8_t colour[4]; }
        kDrawLines2D,     // { float pos[2]; uint8_t colour[4]; }
        kDrawText2D,      // { float pos[2]; float uv[2]; uint8_t colour[4]; }
        kNumVertexDrawRenderData,

        // Additional data for kDrawRenderTextExternal
        kDrawTextInfo3D = kNumVertexDrawRenderData, // DrawTextInfo, metadata for each 3D debug string
        kDrawTextInfo2D,                            // DrawTextInfo, metadata for each 2D debug string
        kDrawTextData,                              // char -- buffer holding all text, guaranteed non-empty if kDrawTextExInfo2/3 is.

        kNumDrawRenderData  // Total render data including extended items
    };

    struct DrawGlyph
    {
        float w;              // width including inter-glyph spacing
        float x0; float x1;   // x bounds in pixels
        float y0; float y1;   // y bounds in pixels
        float s0; float s1;   // u bounds in texture sheet
        float t0; float t1;   // v bounds in texture sheet
    };

    // DrawRenderData types
    struct DrawTextInfo
    {
        int     offset = 0; // offset into text buffer
        int     len = 0;    // length if needed, but will be null-terminated
        Vec2f   coord;      // clip space position
        RGBA8   colour;
    };

    struct DrawVertex2D
    {
        DrawVertex2D()                 : mCoord(vl_zero), mColour(kRGBA8BlackA1) {}
        DrawVertex2D(Vec2f v, RGBA8 c) : mCoord(v), mColour(c) {}
        DrawVertex2D(Vec2f v, Vec4f c) : mCoord(v), mColour(ToRGBA8(c)) {}

        Vec2f  mCoord;
        RGBA8  mColour;
    };

    struct DrawVertexText2D
    {
        DrawVertexText2D()                           : mCoord(vl_zero), mUV(vl_0), mColour(kRGBA8BlackA1) {}
        DrawVertexText2D(Vec2f v, Vec2f uv, RGBA8 c) : mCoord(v), mUV(uv), mColour(c) {}
        DrawVertexText2D(Vec2f v, Vec2f uv, Vec4f c) : mCoord(v), mUV(uv), mColour(ToRGBA8(c)) {}

        Vec2f  mCoord;
        Vec2f  mUV;
        RGBA8  mColour;
    };
    typedef DrawVertexText2D DrawVertexText3D;

    struct DrawVertex3D
    {
        DrawVertex3D()                 : mPosition(vl_zero), mColour(kRGBA8BlackA1) {}
        DrawVertex3D(Vec3f v, RGBA8 c) : mPosition(v),       mColour(c) {}
        DrawVertex3D(Vec3f v, Vec4f c) : mPosition(v),       mColour(ToRGBA8(c)) {}

        Vec3f mPosition;
        RGBA8 mColour;
    };

    void RenderSVG(Draw* dd, FILE* out);  // Render as SVG file. Doesn't support vertex colours, or depth sort in 3D


    // --- Inlines -------------------------------------------------------------

    inline void SetColour(Draw* dd, float r, float g, float b)
    {
        dd->SetColour({r, g, b});
    }

    inline void SetColour(Draw* dd, Vec3f c)
    {
        dd->SetColour(c);
    }

    inline void SetHue(Draw* dd, float hue)
    {
        dd->SetColour(HueColour(hue));
    }
    inline void SetHSV(Draw* dd, Vec3f hsv)
    {
        dd->SetColour(HSVColour(hsv.x, hsv.y, hsv.z));
    }
    inline void SetLabelColour(Draw* dd, int i)
    {
        dd->SetColour(LabelColour(i));
    }

    inline void SetGrey(Draw* dd, float v)
    {
        dd->SetColour(Vec3f(v));
    }

    inline void SetLabelGrey(Draw* dd, int i)
    {
        float g = LabelFloat(i);
        dd->SetColour(Vec3f(g));
    }

    inline void SetAlpha(Draw* dd, float alpha)
    {
        dd->SetAlpha(alpha);
    }

    inline void SetColourAlpha(Draw* dd, float r, float g, float b, float a)
    {
        dd->SetColour({r, g, b});
        dd->SetAlpha(a);
    }

    inline void SetColourAlpha(Draw* dd, Vec4f ca)
    {
        dd->SetColour(ca.AsVec3());
        dd->SetAlpha(ca.w);
    }

    // 2D
    inline void DrawLine(Draw* dd, float x1, float y1, float x2, float y2)
    {
        DrawLine(dd, Vec2f(x1, y1), Vec2f(x2, y2));
    }

    inline void FillLine(Draw* dd, float x1, float y1, float x2, float y2, float w)
    {
        FillLine(dd, Vec2f(x1, y1), Vec2f(x2, y2), w);
    }

    inline void DrawSquare(Draw* dd, Vec2f p, float size)
    {
        DrawRect(dd, p - Vec2f(size), p + Vec2f(size));
    }
    inline void FillSquare(Draw* dd, Vec2f p, float size)
    {
        FillRect(dd, p - Vec2f(size), p + Vec2f(size));
    }

    inline void DrawRect(Draw* dd, float x1, float y1, float x2, float y2)
    {
        DrawRect(dd, {x1, y1}, {x2, y2});
    }
    inline void FillRect(Draw* dd, float x1, float y1, float x2, float y2)
    {
        FillRect(dd, {x1, y1}, {x2, y2});
    }

    inline void DrawAxes2(Draw* dd, Vec2f origin = vl_0, float size = 1.0f)  // ambiguity defeat for use with e.g. VLAxis
    {
        DrawAxes(dd, origin, size);
    }

    inline void DrawCircle(Draw* dd, float x1, float y1, float r)
    {
        DrawCircle(dd, Vec2f(x1, y1), r);
    }
    inline void FillCircle(Draw* dd, float x1, float y1, float r)
    {
        FillCircle(dd, Vec2f(x1, y1), r);
    }
    inline void DrawRing(Draw* dd, float x1, float y1, float r, float width)
    {
        DrawRing(dd, Vec2f(x1, y1), r, width);
    }
    inline void FillRing(Draw* dd, float x1, float y1, float r, float width)
    {
        FillRing(dd, Vec2f(x1, y1), r, width);
    }

    inline void SetTransform(Draw* dd, const Mat3f& xform)
    {
        dd->SetTransform2D(xform);
    }

    inline void PushTransform2(Draw* dd)
    {
        dd->PushTransform2D();
    }

    inline void PopTransform2(Draw* dd)
    {
        dd->PopTransform2D();
    }

    inline void PushTransform(Draw* dd, const Mat3f& xform)
    {
        dd->PushTransform2D();
        dd->PreTransform2D(xform);
    }

    inline void PopTransform(Draw* dd, const Mat3f&)
    {
        dd->PopTransform2D();
    }

    inline Vec2f DrawText(Draw* dd, Vec2f c, const char* str) // draw with top-left point x,y
    {
        return DrawText(dd, c, vl_0, str);
    }

    inline Vec2f DrawTextCentred(Draw* dd, Vec2f c, const char* str)
    {
        return DrawTextCentred(dd, c, vl_0, str);
    }

    inline Vec2f DrawText(Draw* dd, float x, float y, const char* str)
    {
        return DrawText(dd, {x, y}, vl_0, str);
    }

    inline Vec2f DrawTextCentred(Draw* dd, float x, float y, const char* str)
    {
        return DrawTextCentred(dd, Vec2f(x, y), vl_0, str);
    }

    // 3D
    inline void DrawLine(Draw* dd, float x1, float y1, float z1, float x2, float y2, float z2)
    {
        DrawLine(dd, Vec3f(x1, y1, z1), Vec3f(x2, y2, z2));
    }

    inline void FillLine(Draw* dd, float x1, float y1, float z1, float x2, float y2, float z2, float w)
    {
        FillLine(dd, Vec3f(x1, y1, z1), Vec3f(x2, y2, z2), w);
    }

    inline void DrawCube(Draw* dd, Vec3f p, float size)
    {
        DrawBox(dd, p - Vec3f(size), p + Vec3f(size));
    }
    inline void FillCube(Draw* dd, Vec3f p, float size)
    {
        FillBox(dd, p - Vec3f(size), p + Vec3f(size));
    }

    inline void DrawAxes3(Draw* dd, Vec3f origin = vl_0, float size = 1.0f)  // ambiguity defeat for use with e.g. VLAxis
    {
        DrawAxes(dd, origin, size);
    }

    inline void DrawSquare(Draw* dd, Vec3f p, float size)
    {
        DrawRect(dd, p, Vec2f(size));
    }
    inline void FillSquare(Draw* dd, Vec3f p, float size)
    {
        FillRect(dd, p, Vec2f(size));
    }

    inline void SetTransform(Draw* dd, const Mat4f& xform)
    {
        dd->SetTransform3D(xform);
    }

    inline void PushTransform3(Draw* dd)
    {
        dd->PushTransform3D();
    }

    inline void PopTransform3(Draw* dd)
    {
        dd->PopTransform3D();
    }

    inline void PushTransform(Draw* dd, const Mat4f& xform)
    {
        dd->PushTransform3D();
        dd->PreTransform3D(xform);
    }

    inline void PopTransform(Draw* dd, const Mat4f&)
    {
        dd->PopTransform3D();
    }

    // Draw
    inline void Draw::SetScreenSize(Vec2f ss)
    {
        mScreenSize = ss;
        mInvScreenSize = Vec2f(vl_one) / mScreenSize;
    }

    inline void Draw::SetWorldToClip(const Mat4f& m)
    {
        mWorldToClip = m;
    }

    inline const Mat3f& Draw::Transform2D() const
    {
        return mTransform2D;
    }

    inline const Mat4f& Draw::Transform3D() const
    {
        return mTransform3D;
    }

    inline Vec2f Draw::ScreenSize() const
    {
        return mScreenSize;
    }

    inline const Mat4f& Draw::WorldToClip() const
    {
        return mWorldToClip;
    }

    inline Mat4f Draw::ModelToClip() const
    {
        return mTransform3D * mWorldToClip;
    }

    inline Vec3f Draw::Facing() const
    {
        return norm_safe(Vec3f(-mWorldToClip.x.z, -mWorldToClip.y.z, -mWorldToClip.z.z));
    }

    inline bool Draw::Has2DTransform() const
    {
        return !mTransformStack2D.empty();
    }

    inline int DrawTextRect::LineCount() const
    {
        return size_i(mLines);
    }

    inline bool DrawTextRect::IsEmpty() const
    {
        return mLines.empty();
    }
}

#endif
