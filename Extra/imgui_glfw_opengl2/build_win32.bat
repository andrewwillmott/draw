@REM Build for Visual Studio compiler. Run your copy of vcvars32.bat or vcvarsall.bat to setup command-line compiler.
@REM Set IMGUI_DIR to your local copy of imgui, e.g. "set IMGUI_DIR=C:\dev\imgui" before running.
@REM GLFW defaults to the prebuilt copy in imgui's examples; set GLFW_DIR to override.
@if "%IMGUI_DIR%"=="" set IMGUI_DIR=..\..\..\imgui
@if "%GLFW_DIR%"=="" set GLFW_DIR=%IMGUI_DIR%\examples\libs\glfw
@set DRAW_DIR=..\..
@set OUT_DIR=Debug
@set OUT_EXE=example_glfw_opengl2
@set INCLUDES=/I%IMGUI_DIR% /I%IMGUI_DIR%\backends /I%GLFW_DIR%\include /I%DRAW_DIR% /I%DRAW_DIR%\Extra
@set SOURCES=main.cpp %IMGUI_DIR%\backends\imgui_impl_opengl2.cpp %IMGUI_DIR%\backends\imgui_impl_glfw.cpp %IMGUI_DIR%\imgui*.cpp
@set DRAW_SOURCES=%DRAW_DIR%\Draw.cpp %DRAW_DIR%\Colour.cpp %DRAW_DIR%\VL234f.cpp %DRAW_DIR%\Extra\TestDraw.cpp %DRAW_DIR%\Extra\DrawImGui.cpp %DRAW_DIR%\Extra\TestDrawImGui.cpp
@set LIBS=/LIBPATH:%GLFW_DIR%\lib-vc2010-32 glfw3.lib opengl32.lib gdi32.lib shell32.lib
mkdir %OUT_DIR%
cl /nologo /Zi /MD /utf-8 /EHsc %INCLUDES% %SOURCES% %DRAW_SOURCES% /Fe%OUT_DIR%/%OUT_EXE%.exe /Fo%OUT_DIR%/ /link %LIBS%
