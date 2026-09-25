//
// Draw.cpp
//
// Minimal GLFW + OpenGL 3.3 core app that draws a triangle
//
// Build (macOS, Homebrew GLFW):
//   c++ --std=c++11 -O2 Triangle.cpp -o triangle -I/opt/homebrew/include -L/opt/homebrew/lib -lglfw -framework OpenGL
//

#include "TestDraw.hpp"
#include "DrawFont.hpp"

#define GL_SILENCE_DEPRECATION
#define GLFW_INCLUDE_GLCOREARB
#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdlib.h>

using namespace DD;

namespace
{
    const char* kDrawVertexShader = R"(
        #version 330 core
        uniform mat4 uToClip;
        layout(location = 0) in vec4 aPos;      // 2D positions get z = 0, w = 1 by default
        layout(location = 1) in vec4 aColour;
        out vec4 vColour;

        void main()
        {
            vColour = aColour;
            gl_Position = uToClip * aPos;
        }
    )";

    const char* kDrawFragmentShader = R"(
        #version 330 core
        in vec4 vColour;
        out vec4 fragColour;

        void main()
        {
            fragColour = vColour;
        }
    )";

    const char* kDrawTextVertexShader = R"(
        #version 330 core
        layout(location = 0) in vec4 aPos;      // 2D positions get z = 0, w = 1 by default
        layout(location = 1) in vec4 aColour;
        layout(location = 2) in vec2 aUV;
        out vec4 vColour;
        out vec2 vUV;

        void main()
        {
            vColour = aColour;
            vUV = aUV;
            gl_Position = aPos;
        }
    )";

    const char* kDrawTextFragmentShader = R"(
        #version 330 core
        uniform sampler2D uFont;
        in vec4 vColour;
        in vec2 vUV;
        out vec4 fragColour;

        void main()
        {
            fragColour = vColour * texture(uFont, vUV).r;  // colours are premultiplied
        }
    )";

    GLuint sDrawProgram     = 0;
    GLuint sDrawTextProgram = 0;
    GLint  sWorldToClip     = -1;
    GLuint sVAO             = 0;
    GLuint sVBO             = 0;
    GLuint sFontTexture     = 0;

    GLuint CompileShader(GLenum type, const char* source)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            fprintf(stderr, "Shader compile error:\n%s\n", log);
            exit(1);
        }

        return shader;
    }

    GLuint CreateProgram(const char* vertexShader, const char* fragmentShader)
    {
        GLuint vs = CompileShader(GL_VERTEX_SHADER,   vertexShader);
        GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fragmentShader);

        GLuint program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);

        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            fprintf(stderr, "Program link error:\n%s\n", log);
            exit(1);
        }

        glDeleteShader(vs);
        glDeleteShader(fs);

        return program;
    }

    void InitGL()
    {
        sDrawProgram = CreateProgram(kDrawVertexShader, kDrawFragmentShader);
        sDrawTextProgram = CreateProgram(kDrawTextVertexShader, kDrawTextFragmentShader);

        sWorldToClip = glGetUniformLocation(sDrawProgram, "uToClip");

        glGenVertexArrays(1, &sVAO);
        glGenBuffers(1, &sVBO);

        glBindVertexArray(sVAO);
        glBindBuffer(GL_ARRAY_BUFFER, sVBO);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);

        glUseProgram(sDrawTextProgram);
        glUniform1i(glGetUniformLocation(sDrawTextProgram, "uFont"), 0);
    }

    // Create texture from L8 font bitmap. Core profile has no GL_LUMINANCE, so use GL_R8.
    void InitFontTexture(int w, int h, const char* data)
    {
        glGenTextures(1, &sFontTexture);
        glBindTexture(GL_TEXTURE_2D, sFontTexture);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);  // rows are tightly packed bytes
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, data);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void ShutdownGL()
    {
        glDeleteTextures(1, &sFontTexture);
        glDeleteBuffers(1, &sVBO);
        glDeleteVertexArrays(1, &sVAO);
        glDeleteProgram(sDrawProgram);
        glDeleteProgram(sDrawTextProgram);
    }

    // Upload 'count' vertices and draw them as 'mode'. Positions are floats
    // at the start of each vertex, colours are RGBA8 at 'colourOffset'.
    void DrawVertexArray(GLenum mode, int count, int stride, const uint8_t* data, int posComponents, size_t colourOffset, const Mat4f& toClip)
    {
        glBufferData(GL_ARRAY_BUFFER, count * stride, data, GL_STREAM_DRAW);

        glVertexAttribPointer(0, posComponents, GL_FLOAT,         GL_FALSE, stride, (void*) 0);
        glVertexAttribPointer(1, 4,             GL_UNSIGNED_BYTE, GL_TRUE,  stride, (void*) colourOffset);

        glUseProgram(sDrawProgram);     // must precede glUniform*, which targets the current program
        glUniformMatrix4fv(sWorldToClip, 1, GL_FALSE, toClip.Ref());

        glDrawArrays(mode, 0, count);
    }

    void DrawVertexTextArray(GLenum mode, int count, int stride, const uint8_t* data, const Mat4f& toClip)
    {
        glBufferData(GL_ARRAY_BUFFER, count * stride, data, GL_STREAM_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT        , GL_FALSE, stride, (void*) 0);
        glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE , stride, (void*) offsetof(DrawVertexText2D, mColour));
        glVertexAttribPointer(2, 2, GL_FLOAT        , GL_FALSE, stride, (void*) offsetof(DrawVertexText2D, mUV));
        glEnableVertexAttribArray(2);

        glUseProgram(sDrawTextProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sFontTexture);

        glDrawArrays(mode, 0, count);

        glDisableVertexAttribArray(2);  // other draws share this VAO and don't supply UVs
    }

    void ErrorCallback(int error, const char* description)
    {
        fprintf(stderr, "GLFW error %d: %s\n", error, description);
    }

    bool sShow2D = true;
    bool sAnim3D = true;

    void KeyCallback(GLFWwindow* window, int key, int, int action, int)
    {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);

        if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
            sShow2D = !sShow2D;

        if (key == GLFW_KEY_A && action == GLFW_PRESS)
            sAnim3D = !sAnim3D;
    }
}

void RenderGL(Draw* dd)
{
    Vec2f ss = dd->ScreenSize();

    glCullFace(GL_BACK);

    int count = 0;
    int stride = 0;
    const uint8_t* data = nullptr;

    glBindVertexArray(sVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sVBO);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);    // Draw colours are premultiplied

    if (dd->RenderData(kDrawTris3D, &count, &stride, &data))
        DrawVertexArray(GL_TRIANGLES, count, stride, data, 3, offsetof(DrawVertex3D, mColour), dd->WorldToClip());

    if (dd->RenderData(kDrawLines3D, &count, &stride, &data))
        DrawVertexArray(GL_LINES, count, stride, data, 3, offsetof(DrawVertex3D, mColour), dd->WorldToClip());

    if (dd->RenderData(kDrawText3D, &count, &stride, &data))
        DrawVertexTextArray(GL_TRIANGLES, count, stride, data, vl_I);

    // 2D
    glCullFace(GL_NONE);

    if (dd->RenderData(kDrawTris2D, &count, &stride, &data))
        DrawVertexArray(GL_TRIANGLES, count, stride, data, 2, offsetof(DrawVertex2D, mColour), vl_I);

    if (dd->RenderData(kDrawLines2D, &count, &stride, &data))
        DrawVertexArray(GL_LINES, count, stride, data, 2, offsetof(DrawVertex2D, mColour), vl_I);

    if (dd->RenderData(kDrawText2D, &count, &stride, &data))
        DrawVertexTextArray(GL_TRIANGLES, count, stride, data, vl_I);
}

int main()
{
    glfwSetErrorCallback(ErrorCallback);

    if (!glfwInit())
        return 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);   // required on macOS

    GLFWwindow* window = glfwCreateWindow(1024, 768, "Draw", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSwapInterval(1);

    InitGL();

    // Set up Draw
    int windowWidth, windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);

    Draw draw(windowWidth, windowHeight);

   // hack together camera...
    Mat4f cameraToWorld = HRTrans4f({0, 0, 40}) * HRRot4f(vl_x, vl_quarterPi);

    float aspect = windowWidth / float(windowHeight);
    Mat4f cameraToClip = HRPersp4f(45.0f * aspect, 45.0f, 1.0f, 300.0f);

    Mat4f worldToClip = InvHRRigid(cameraToWorld) * cameraToClip;

    draw.SetWorldToClip(worldToClip);

    int fw;
    int fh;
    const char* fontData = CreateFontTexture(&fw, &fh);
    InitFontTexture(fw, fh, fontData);

    SetupFontTable(&draw);
    draw.SetRenderOptions(kDrawRenderTextTris);

    while (!glfwWindowShouldClose(window))
    {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        glClearColor(0.1f, 0.3f, 0.5f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        double t = sAnim3D ? glfwGetTime() : 0.0;
        draw.SetWorldToClip(HRRot4f(vl_z, float(t * 0.25)) * worldToClip);

        if (sShow2D)
            TestDraw2D(&draw);
        else
            TestDraw3D(&draw);

        SetColour(&draw, kColourYellow);
        float x = -10, y = 10, yStep = draw.TextHeight();
        DrawText(&draw, x, y, "<space>: toggle 2d/3d"); y += yStep;
        DrawText(&draw, x, y, "<a>: toggle anim"); y += yStep;

        RenderGL(&draw);

        draw.Clear();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ShutdownGL();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
