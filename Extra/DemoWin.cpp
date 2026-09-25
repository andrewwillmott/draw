//
// TestDrawWin.cpp
//
// Minimal Win32 + Direct3D 11 app that renders the Draw test scenes.
// Equivalent of TestDrawGL.cpp. Space toggles 2D/3D, Escape quits.
//
// Build (MSVC, from a Developer Command Prompt in the Draw directory):
//   cl /std:c++17 /EHsc /Zi /DVL_DEBUG Extra\DemoWin.cpp Extra\DrawFont.cpp TestDraw.cpp Draw.cpp VL234f.cpp Colour.cpp /Fe:demoWin.exe
//
// Build (MinGW-w64 / clang):
//   make demoWin
//

#include "TestDraw.hpp"
#include "DrawFont.hpp"

#ifndef NOMINMAX
    #define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
// Same as it ever was
#undef DrawText

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
    #pragma comment(lib, "user32.lib")
    #pragma comment(lib, "d3d11.lib")
    #pragma comment(lib, "d3dcompiler.lib")
#endif

using namespace DD;

namespace
{
    // Draw's matrices use the row-vector convention (v * M), so declare
    // row_major and post-multiply. GL clip z is [-w, w], D3D's is [0, w],
    // so remap z to avoid losing the near half of the frustum.
    const char* kDrawShader = R"(
        cbuffer Constants : register(b0)
        {
            row_major float4x4 uToClip;
        };

        struct VSIn
        {
            float4 aPos    : POSITION;      // 2D positions get z = 0, w = 1 by default
            float4 aColour : COLOR;
        };

        struct VSOut
        {
            float4 pos     : SV_Position;
            float4 vColour : COLOR;
        };

        VSOut VSMain(VSIn i)
        {
            VSOut o;
            o.pos = mul(i.aPos, uToClip);
            o.pos.z = 0.5 * (o.pos.z + o.pos.w);
            o.vColour = i.aColour;
            return o;
        }

        float4 PSMain(VSOut i) : SV_Target
        {
            return i.vColour;
        }
    )";

    const char* kDrawTextShader = R"(
        Texture2D    uFont        : register(t0);
        SamplerState uFontSampler : register(s0);

        struct VSIn
        {
            float4 aPos    : POSITION;      // 2D positions get z = 0, w = 1 by default
            float4 aColour : COLOR;
            float2 aUV     : TEXCOORD;
        };

        struct VSOut
        {
            float4 pos     : SV_Position;
            float4 vColour : COLOR;
            float2 vUV     : TEXCOORD;
        };

        VSOut VSMain(VSIn i)
        {
            VSOut o;
            o.pos = i.aPos;
            o.vColour = i.aColour;
            o.vUV = i.aUV;
            return o;
        }

        float4 PSMain(VSOut i) : SV_Target
        {
            return i.vColour * uFont.Sample(uFontSampler, i.vUV).r;  // colours are premultiplied
        }
    )";

    template<class T> void SafeRelease(T*& p)
    {
        if (p)
        {
            p->Release();
            p = nullptr;
        }
    }

    void CheckHR(HRESULT hr, const char* what)
    {
        if (FAILED(hr))
        {
            fprintf(stderr, "%s failed: 0x%08lx\n", what, (unsigned long) hr);
            exit(1);
        }
    }

    ID3D11Device*           sDevice         = nullptr;
    ID3D11DeviceContext*    sContext        = nullptr;
    IDXGISwapChain*         sSwapChain      = nullptr;
    ID3D11RenderTargetView* sRTV            = nullptr;

    ID3D11VertexShader*     sDrawVS         = nullptr;
    ID3D11PixelShader*      sDrawPS         = nullptr;
    ID3D11VertexShader*     sDrawTextVS     = nullptr;
    ID3D11PixelShader*      sDrawTextPS     = nullptr;

    ID3D11InputLayout*      sLayout2D       = nullptr;
    ID3D11InputLayout*      sLayout3D       = nullptr;
    ID3D11InputLayout*      sLayoutText     = nullptr;

    ID3D11Buffer*           sVB             = nullptr;
    UINT                    sVBSize         = 0;
    ID3D11Buffer*           sConstants      = nullptr;

    ID3D11Texture2D*          sFontTexture  = nullptr;
    ID3D11ShaderResourceView* sFontSRV      = nullptr;
    ID3D11SamplerState*       sFontSampler  = nullptr;

    ID3D11BlendState*       sBlendState     = nullptr;
    ID3D11RasterizerState*  sRasterState    = nullptr;

    ID3DBlob* CompileShader(const char* source, const char* entry, const char* target)
    {
        ID3DBlob* code   = nullptr;
        ID3DBlob* errors = nullptr;

        HRESULT hr = D3DCompile(source, strlen(source), nullptr, nullptr, nullptr, entry, target, D3DCOMPILE_ENABLE_STRICTNESS, 0, &code, &errors);

        if (FAILED(hr))
        {
            fprintf(stderr, "Shader compile error:\n%s\n", errors ? (const char*) errors->GetBufferPointer() : "unknown");
            exit(1);
        }

        SafeRelease(errors);
        return code;
    }

    ID3D11InputLayout* CreateLayout(const D3D11_INPUT_ELEMENT_DESC* elts, UINT numElts, ID3DBlob* vsCode)
    {
        ID3D11InputLayout* layout = nullptr;
        CheckHR(sDevice->CreateInputLayout(elts, numElts, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &layout), "CreateInputLayout");
        return layout;
    }

    void CreateRenderTarget()
    {
        ID3D11Texture2D* backBuffer = nullptr;
        CheckHR(sSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**) &backBuffer), "GetBuffer");
        CheckHR(sDevice->CreateRenderTargetView(backBuffer, nullptr, &sRTV), "CreateRenderTargetView");
        SafeRelease(backBuffer);
    }

    void InitD3D(HWND hwnd)
    {
        DXGI_SWAP_CHAIN_DESC scd = {};
        scd.BufferCount       = 2;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow      = hwnd;
        scd.SampleDesc.Count  = 1;
        scd.Windowed          = TRUE;
        scd.SwapEffect        = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        UINT flags = 0;
    #ifdef VL_DEBUG
        flags |= D3D11_CREATE_DEVICE_DEBUG;
    #endif

        HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, nullptr, 0, D3D11_SDK_VERSION, &scd, &sSwapChain, &sDevice, nullptr, &sContext);

        if (FAILED(hr) && (flags & D3D11_CREATE_DEVICE_DEBUG))  // debug layer may not be installed
            hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &scd, &sSwapChain, &sDevice, nullptr, &sContext);

        CheckHR(hr, "D3D11CreateDeviceAndSwapChain");

        CreateRenderTarget();

        // Shaders + input layouts
        ID3DBlob* vsCode     = CompileShader(kDrawShader,     "VSMain", "vs_5_0");
        ID3DBlob* psCode     = CompileShader(kDrawShader,     "PSMain", "ps_5_0");
        ID3DBlob* vsTextCode = CompileShader(kDrawTextShader, "VSMain", "vs_5_0");
        ID3DBlob* psTextCode = CompileShader(kDrawTextShader, "PSMain", "ps_5_0");

        CheckHR(sDevice->CreateVertexShader(vsCode    ->GetBufferPointer(), vsCode    ->GetBufferSize(), nullptr, &sDrawVS),     "CreateVertexShader");
        CheckHR(sDevice->CreatePixelShader (psCode    ->GetBufferPointer(), psCode    ->GetBufferSize(), nullptr, &sDrawPS),     "CreatePixelShader");
        CheckHR(sDevice->CreateVertexShader(vsTextCode->GetBufferPointer(), vsTextCode->GetBufferSize(), nullptr, &sDrawTextVS), "CreateVertexShader");
        CheckHR(sDevice->CreatePixelShader (psTextCode->GetBufferPointer(), psTextCode->GetBufferSize(), nullptr, &sDrawTextPS), "CreatePixelShader");

        const D3D11_INPUT_ELEMENT_DESC layout2D[] =
        {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,   0, offsetof(DrawVertex2D, mCoord),  D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(DrawVertex2D, mColour), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        const D3D11_INPUT_ELEMENT_DESC layout3D[] =
        {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(DrawVertex3D, mPosition), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM,  0, offsetof(DrawVertex3D, mColour),   D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        const D3D11_INPUT_ELEMENT_DESC layoutText[] =
        {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,   0, offsetof(DrawVertexText2D, mCoord),  D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(DrawVertexText2D, mColour), D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,   0, offsetof(DrawVertexText2D, mUV),     D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };

        sLayout2D   = CreateLayout(layout2D,   HL_SIZE(layout2D),   vsCode);
        sLayout3D   = CreateLayout(layout3D,   HL_SIZE(layout3D),   vsCode);
        sLayoutText = CreateLayout(layoutText, HL_SIZE(layoutText), vsTextCode);

        SafeRelease(vsCode);
        SafeRelease(psCode);
        SafeRelease(vsTextCode);
        SafeRelease(psTextCode);

        // Constant buffer for uToClip
        D3D11_BUFFER_DESC cbd = {};
        cbd.ByteWidth      = sizeof(Mat4f);
        cbd.Usage          = D3D11_USAGE_DYNAMIC;
        cbd.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
        cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        CheckHR(sDevice->CreateBuffer(&cbd, nullptr, &sConstants), "CreateBuffer");

        // Standard alpha blending
        D3D11_BLEND_DESC bd = {};
        bd.RenderTarget[0].BlendEnable           = TRUE;
        bd.RenderTarget[0].SrcBlend              = D3D11_BLEND_ONE;         // Draw colours are premultiplied
        bd.RenderTarget[0].DestBlend             = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOp               = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha         = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlendAlpha        = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOpAlpha          = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        CheckHR(sDevice->CreateBlendState(&bd, &sBlendState), "CreateBlendState");

        // No culling, as with the GL version
        D3D11_RASTERIZER_DESC rd = {};
        rd.FillMode        = D3D11_FILL_SOLID;
        rd.CullMode        = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE;
        CheckHR(sDevice->CreateRasterizerState(&rd, &sRasterState), "CreateRasterizerState");
    }

    // Create texture from L8 font bitmap.
    void InitFontTexture(int w, int h, const char* data)
    {
        D3D11_TEXTURE2D_DESC td = {};
        td.Width            = w;
        td.Height           = h;
        td.MipLevels        = 1;
        td.ArraySize        = 1;
        td.Format           = DXGI_FORMAT_R8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage            = D3D11_USAGE_IMMUTABLE;
        td.BindFlags        = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA init = {};
        init.pSysMem     = data;
        init.SysMemPitch = w;   // rows are tightly packed bytes

        CheckHR(sDevice->CreateTexture2D(&td, &init, &sFontTexture), "CreateTexture2D");
        CheckHR(sDevice->CreateShaderResourceView(sFontTexture, nullptr, &sFontSRV), "CreateShaderResourceView");

        D3D11_SAMPLER_DESC sd = {};
        sd.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU       = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressV       = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressW       = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sd.MaxLOD         = D3D11_FLOAT32_MAX;
        CheckHR(sDevice->CreateSamplerState(&sd, &sFontSampler), "CreateSamplerState");
    }

    void ResizeD3D(UINT width, UINT height)
    {
        if (!sSwapChain || width == 0 || height == 0)
            return;

        sContext->OMSetRenderTargets(0, nullptr, nullptr);
        SafeRelease(sRTV);
        CheckHR(sSwapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0), "ResizeBuffers");
        CreateRenderTarget();
    }

    void ShutdownD3D()
    {
        if (sContext)
            sContext->ClearState();

        SafeRelease(sFontSampler);
        SafeRelease(sFontSRV);
        SafeRelease(sFontTexture);
        SafeRelease(sRasterState);
        SafeRelease(sBlendState);
        SafeRelease(sConstants);
        SafeRelease(sVB);
        SafeRelease(sLayoutText);
        SafeRelease(sLayout3D);
        SafeRelease(sLayout2D);
        SafeRelease(sDrawTextPS);
        SafeRelease(sDrawTextVS);
        SafeRelease(sDrawPS);
        SafeRelease(sDrawVS);
        SafeRelease(sRTV);
        SafeRelease(sSwapChain);
        SafeRelease(sContext);
        SafeRelease(sDevice);
    }

    // Copy vertices into the shared dynamic vertex buffer, growing it if necessary.
    void UploadVertices(int count, int stride, const uint8_t* data)
    {
        UINT size = UINT(count * stride);

        if (size > sVBSize)
        {
            SafeRelease(sVB);

            sVBSize = size + size / 2;

            D3D11_BUFFER_DESC bd = {};
            bd.ByteWidth      = sVBSize;
            bd.Usage          = D3D11_USAGE_DYNAMIC;
            bd.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
            bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            CheckHR(sDevice->CreateBuffer(&bd, nullptr, &sVB), "CreateBuffer");
        }

        D3D11_MAPPED_SUBRESOURCE mapped;
        CheckHR(sContext->Map(sVB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Map");
        memcpy(mapped.pData, data, size);
        sContext->Unmap(sVB, 0);

        UINT offset = 0;
        UINT stride_u = UINT(stride);
        sContext->IASetVertexBuffers(0, 1, &sVB, &stride_u, &offset);
    }

    // Upload 'count' vertices and draw them with 'topology'. The layout
    // determines whether positions are 2D or 3D.
    void DrawVertexArray(D3D11_PRIMITIVE_TOPOLOGY topology, int count, int stride, const uint8_t* data, ID3D11InputLayout* layout, const Mat4f& toClip)
    {
        UploadVertices(count, stride, data);

        D3D11_MAPPED_SUBRESOURCE mapped;
        CheckHR(sContext->Map(sConstants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Map");
        memcpy(mapped.pData, toClip.Ref(), sizeof(Mat4f));
        sContext->Unmap(sConstants, 0);

        sContext->IASetInputLayout(layout);
        sContext->IASetPrimitiveTopology(topology);
        sContext->VSSetShader(sDrawVS, nullptr, 0);
        sContext->VSSetConstantBuffers(0, 1, &sConstants);
        sContext->PSSetShader(sDrawPS, nullptr, 0);

        sContext->Draw(count, 0);
    }

    void DrawVertexTextArray(D3D11_PRIMITIVE_TOPOLOGY topology, int count, int stride, const uint8_t* data)
    {
        UploadVertices(count, stride, data);

        sContext->IASetInputLayout(sLayoutText);
        sContext->IASetPrimitiveTopology(topology);
        sContext->VSSetShader(sDrawTextVS, nullptr, 0);
        sContext->PSSetShader(sDrawTextPS, nullptr, 0);
        sContext->PSSetShaderResources(0, 1, &sFontSRV);
        sContext->PSSetSamplers(0, 1, &sFontSampler);

        sContext->Draw(count, 0);
    }

    bool sShow2D = true;
    bool sAnim3D = true;

    LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE)
                DestroyWindow(hwnd);
            else if (wParam == VK_SPACE)
                sShow2D = !sShow2D;
            else if (wParam == 'A')
                sAnim3D = !sAnim3D;
            return 0;

        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED)
                ResizeD3D(LOWORD(lParam), HIWORD(lParam));
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

    double GetTime()
    {
        static LARGE_INTEGER sFreq  = {};
        static LARGE_INTEGER sStart = {};

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);

        if (sFreq.QuadPart == 0)
        {
            QueryPerformanceFrequency(&sFreq);
            sStart = now;
        }

        return double(now.QuadPart - sStart.QuadPart) / double(sFreq.QuadPart);
    }
}

void RenderD3D(Draw* dd)
{
    int count = 0;
    int stride = 0;
    const uint8_t* data = nullptr;

    const float blendFactor[4] = { 0, 0, 0, 0 };
    sContext->OMSetBlendState(sBlendState, blendFactor, 0xFFFFFFFF);
    sContext->RSSetState(sRasterState);

    if (dd->RenderData(kDrawTris3D, &count, &stride, &data))
        DrawVertexArray(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, count, stride, data, sLayout3D, dd->WorldToClip());

    if (dd->RenderData(kDrawLines3D, &count, &stride, &data))
        DrawVertexArray(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, count, stride, data, sLayout3D, dd->WorldToClip());

    if (dd->RenderData(kDrawText3D, &count, &stride, &data))
        DrawVertexTextArray(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, count, stride, data);

    // 2D
    if (dd->RenderData(kDrawTris2D, &count, &stride, &data))
        DrawVertexArray(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, count, stride, data, sLayout2D, vl_I);

    if (dd->RenderData(kDrawLines2D, &count, &stride, &data))
        DrawVertexArray(D3D11_PRIMITIVE_TOPOLOGY_LINELIST, count, stride, data, sLayout2D, vl_I);

    if (dd->RenderData(kDrawText2D, &count, &stride, &data))
        DrawVertexTextArray(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, count, stride, data);
}

int main()
{
    HINSTANCE instance = GetModuleHandleA(nullptr);

    WNDCLASSEXA wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = instance;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "DrawWindow";

    if (!RegisterClassExA(&wc))
        return 1;

    // Size the window so the client area is 1024 x 768
    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT rect = { 0, 0, 1024, 768 };
    AdjustWindowRect(&rect, style, FALSE);

    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "Draw", style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, instance, nullptr);
    if (!hwnd)
        return 1;

    InitD3D(hwnd);

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    // Set up Draw
    RECT client;
    GetClientRect(hwnd, &client);
    int windowWidth  = client.right - client.left;
    int windowHeight = client.bottom - client.top;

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

    bool running = true;

    while (running)
    {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                running = false;

            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        if (!running)
            break;

        GetClientRect(hwnd, &client);
        int width  = client.right - client.left;
        int height = client.bottom - client.top;

        if (width == 0 || height == 0)  // minimised
        {
            Sleep(10);
            continue;
        }

        // Flip-model swap chains unbind the render target on Present, so rebind every frame
        sContext->OMSetRenderTargets(1, &sRTV, nullptr);

        D3D11_VIEWPORT viewport = { 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
        sContext->RSSetViewports(1, &viewport);

        const float clearColour[4] = { 0.1f, 0.3f, 0.5f, 1.0f };
        sContext->ClearRenderTargetView(sRTV, clearColour);


        double t = sAnim3D ? GetTime() : 0.0;
        draw.SetWorldToClip(HRRot4f(vl_z, float(t * 0.25)) * worldToClip);

        if (sShow2D)
            TestDraw2D(&draw);
        else
            TestDraw3D(&draw);

        SetColour(&draw, kColourYellow);
        float x = -10, y = 10, yStep = draw.TextHeight();
        DrawText(&draw, x, y, "<space>: toggle 2d/3d"); y += yStep;
        DrawText(&draw, x, y, "<a>: toggle anim"); y += yStep;

        RenderD3D(&draw);

        draw.Clear();

        sSwapChain->Present(1, 0);
    }

    ShutdownD3D();

    UnregisterClassA(wc.lpszClassName, instance);
    return 0;
}
