# Draw

A simple immediate-mode 2D/3D drawing API, intended for development and debug
visualisation, particularly for games or graphical apps.

<p align="center">
<img src="Extra/draw2D.png" width="47%">
<img src="Extra/draw3D.png" width="47%">
</p>

## Introduction

Back in the mists of time, when the original OpenGL API was still extant, a
handy feature was that you could draw wireframe and filled debug annotations in
your scene using the simple but flexible glBegin/glVertex*/glEnd API. This was
soon discarded in favour of more efficient bulk-vertex-array APIs focused on
static geometry, but this kind of on-the-fly draw functionality was useful
enough that I've always kept a simple version of it around as a high level
toolkit to help with game development. Both for drawing indicators within a 3D
scene, and also for constructing simple 2D debug info HUDs.

This evolved into the Draw class that this repo contains. Its purpose is to take
various useful 2D or 3D drawing calls and accumulate them into a larger whole,
ready for rendering. It also supports text rendering, though this requires some
form of font atlas to be supplied. By design there is no shading or render state
support, beyond vertex colour. Lines, triangles, and text, in either 2D or 3D,
are your lot.

Draw itself has no rendering dependencies. Calls accumulate vertex data into
buffers, which a small backend can then submit to the GPU (or anywhere else)
once per frame. This makes it easy to drop into an existing engine or tool, and
also means the same drawing code can be redirected to, e.g., an SVG file or an
ImGui window.

A simple SVG backend (e.g., for offline tool debugging) comes built-in, and
several other example backends are supplied, including one for use in imgui
windows. However, the typical use case is integration into some form of 3D
engine.

### Features

* 2D drawing in screen-space pixels: lines, line strips/loops, thick lines,
  rects, squares, triangles, circles, rings, arrows, axes and grids
* 3D drawing in world space: as above, plus boxes, cubes, spheres, cones,
  cylinders, capsules and frusta
* Most shapes in both outline (`Draw*`) and filled (`Fill*`) forms
* Automatic LOD for tessellated items (circles, spheres, etc.)
* Per-vertex colour triangles, alpha, and additive blending
* Colour helpers, including hue/HSV and well-separated "label" colours and
  greys for distinguishing successive items
* 2D and 3D transform stacks, plus helpers for setting up plot-style
  transforms (e.g., mapping [-1, 1]^2 to the centre of the screen)
* Text, in 2D or anchored to 3D points, with `printf`-style variants, and
  `DrawTextRect` for building up multi-line labels in a backing box
* Automatic LOD for tessellated shapes such as circles and spheres
* Support for either monospaced text via a font texture or shader, or more
  general text via a custom glyph table. A self-contained version of the latter
  is supplied in `Extra/DrawFont.*`.
* SVG output via `RenderSVG()`


## Usage

The main API is a set of free functions in the `DD` namespace that take a
`Draw*` as their first argument:

``` C++
#include "Draw.hpp"

using namespace DD;

Draw draw(1024, 768);   // screen size in pixels

// Each frame...
SetColour(&draw, 1, 0.5f, 0);
FillCircle(&draw, Vec2f(100, 100), 20);

SetLabelColour(&draw, 3);
DrawLineStrip(&draw, numPoints, points);
DrawTextF(&draw, 10, 10, "frame %d", frame);  // -ve coords are relative to the far edge

// 3D: set up the camera, then draw in world space
draw.SetWorldToClip(worldToClip);
SetColour(&draw, kColourYellow);
DrawSphere(&draw, Vec3f(0, 0, 5), 2);
FillArrow(&draw, Vec3f(0, 0, 1), Vec3f(0, 0, 3), 0.5f);
DrawAxes3(&draw, vl_0, 2.0f);

DrawTextRect label;
label.Printf("pos: %g %g %g", p.x, p.y, p.z);
label.DrawText(&draw, p, {10, 0});   // label anchored to world point p

// ... render (see below), then reset for the next frame
draw.Clear();
```

Transforms work as a stack, so drawing code can be composed:

``` C++
Mat3f xform = HRTrans3f(offset);   // 2D transforms are Mat3f, 3D are Mat4f
PushTransform(&draw, xform);
...
PopTransform(&draw, xform);

PushPlotTransform(&draw, 20);   // map [-1, 1]^2 to the screen, with 20px padding
DrawGrid(&draw, vl_0, 8, 8, 0.25f);  // grid is centred on the given point
PopTransform2(&draw);
```

See [Draw.hpp](Draw.hpp) for the full list of functions, and
[Extra/TestDraw.cpp](Extra/TestDraw.cpp) for usage examples for most of them.


## Building

The library is plain C++11 with no external dependencies. To build the release
and debug static libraries, `libdraw.a` and `libdrawd.a`:

    make

To install them and the headers under `/usr/local` (or `PREFIX`):

    make install
    make install PREFIX=/usr/local

`make clean` removes all build products. The usual `CXX`, `CXXFLAGS` and
`OPTS` variables can be overridden.

For Windows, you'll want to drop Draw.hpp/cpp, Colour.hpp/cpp, VL234f.hpp/cpp
and Defs.hpp into your MSVC project.

The vector library should be easy to replace with your own, though you'll
need to copy or supply HApply/HProj/RRot3f/HScale3f/HRTrans3f. Likewise
the colour utilities are in their own header for easier replacement.

## Demos

All demos show the same 2D and 3D test scenes from [Extra/TestDraw.cpp](Extra/TestDraw.cpp).

### SVG

No dependencies. Writes the 2D and 3D test scenes to `draw2D.svg` and
`draw3D.svg` in the current directory, which you can then view in a browser.

    make demoSVG
    ./demoSVG

### OpenGL / GLFW

Requires [GLFW](https://www.glfw.org). On macOS, `brew install glfw`; on
Linux, e.g., `apt-get install libglfw-dev`. The Makefile assumes Homebrew's
`/opt/homebrew` paths and the macOS OpenGL framework; on Linux, adjust the
`demoGL` link line to use `-lglfw -lGL`.

    make demoGL
    ./demoGL

`make all` builds the libraries plus the SVG and GL demos.

### Windows / Direct3D 11

With MSVC, from a Developer Command Prompt in the Draw directory:

    cl /std:c++17 /EHsc /Zi /DVL_DEBUG /I. Extra\DemoWin.cpp Extra\DrawFont.cpp Extra\TestDraw.cpp Draw.cpp VL234f.cpp Colour.cpp /Fe:demoWin.exe

Or with MinGW-w64/clang:

    make demoWin

### ImGui

Requires GLFW, as above, plus a local copy of
[Dear ImGui](https://github.com/ocornut/imgui). First set `IMGUI_DIR` in
[Extra/imgui_glfw_opengl2/Makefile](Extra/imgui_glfw_opengl2/Makefile) to
point to it, then:

    make demoImGui

This builds and runs the modified ImGui example, which adds a "Draw" window
showing the test scenes in an ImGui pane, with controls for scaling and
transforming the canvas, and a draggable handle demonstrating mouse
interaction. The relevant code is in
[Extra/TestDrawImGui.cpp](Extra/TestDrawImGui.cpp), which is self-contained
and can be dropped into any existing ImGui app, along with
`Extra/DrawImGui.cpp`, `Extra/TestDraw.cpp` and the library sources.

On Windows, use either `example_glfw_opengl2.vcxproj` (set the `ImGuiDir`
property, or pass `/p:ImGuiDir=...` to msbuild) or `build_win32.bat` (set the
`IMGUI_DIR` environment variable) in the same directory. Both default to
using the prebuilt GLFW libraries that come with ImGui's examples, under
`examples\libs\glfw`.


## Custom Rendering HOWTO

To display the results after each frame's draw calls, query the accumulated
vertex data with `Draw::RenderData()`, submit it, and then call `Clear()`. The
data types are listed in their intended draw order:

| Data           | Vertex format                                 | Coordinates |
|----------------|-----------------------------------------------|-------------|
| `kDrawTris3D`  | `DrawVertex3D`: float pos[3], RGBA8 colour    | world space, use `WorldToClip()` |
| `kDrawLines3D` | `DrawVertex3D`                                | world space, use `WorldToClip()` |
| `kDrawText3D`  | `DrawVertexText3D`: pos[2], uv[2], RGBA8      | clip space  |
| `kDrawTris2D`  | `DrawVertex2D`: float pos[2], RGBA8 colour    | clip space  |
| `kDrawLines2D` | `DrawVertex2D`                                | clip space  |
| `kDrawText2D`  | `DrawVertexText2D`                            | clip space  |

``` C++
int count, stride;
const uint8_t* data;

if (draw.RenderData(kDrawTris3D, &count, &stride, &data))
    SubmitTriangles(count, stride, data, draw.WorldToClip());
...
```

For render state, set:
- Alpha blending: src/dst: one/invSrcAlpha (i.e, premultiplied alpha)
- 2D: depth writes and tests disabled, culling disabled
- 3D: depth writes disabled, depth tests and culling enabled
- Text: additionally enable the texture unit.

Text is emitted as glyph quads, or as triangle pairs if you set
`kDrawRenderTextTris` via `SetRenderOptions()`. Use either
`SetFontMonoSpaced()`, in which case uv.x holds the character code for lookup in
your text shader, or `SetFontTable()` to supply real glyph metrics and texture
coordinates. [Extra/DrawFont.hpp](Extra/DrawFont.hpp) provides a small built-in
bitmap font and matching glyph table.
