#pragma once

#include <windows.h>
#include <tchar.h>
#include <sstream>
#include <d3d11.h>
#include "misc.h"
#include "high_resolution_timer.h"
#include "sprite.h"
#include "wrl.h"
#include "sprite_batch.h"
#include "blendingN.h"
#include "blending.h"
#include <wrl/client.h>
#include "high_resolution_timer.h"
#include <DirectXMath.h>
#include "geometric_primitive.h"
#include "static_mesh.h"
#include "skinned_mesh.h"
#include <functional> // <--- ADD THIS INCLUDE

#include "Input.h"

#ifdef USE_IMGUI
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
extern ImWchar glyphRangesJapanese[];
#endif

#define SCREEN_W 1280
#define SCREEN_H 720

CONST LONG SCREEN_WIDTH{ 1280 };
CONST LONG SCREEN_HEIGHT{ 720 };
CONST BOOL FULLSCREEN{ FALSE };
CONST LPCWSTR APPLICATION_NAME{ L"ILTD's Engine" };

using namespace DirectX;

class framework
{
public:
    CONST HWND hwnd;

    // --- ADD THIS SECTION ---
    // Callback for when initialization is done
    std::function<void(framework&)> on_initialized;

    // Helper to set sprite from main.cpp
    // ------------------------

    struct scene_constants
    {
        DirectX::XMFLOAT4X4 view_projection;
        DirectX::XMFLOAT4 light_direction;
        DirectX::XMFLOAT4 camera_position;
    };

    Microsoft::WRL::ComPtr<ID3D11DeviceContext> immediate_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> render_target_view;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_stencil__view;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler_states[3];
    Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffer[8];
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer_states[5];

    D3D11_VIEWPORT viewport;
    D3D11_VIEWPORT viewport1;

    ID3D11Device* GetDevice() const { return device.Get(); }

    sprite* sprites[8];

    sprite_batch* sprite_batches[8];

    // Run one frame (call update + render)
    void tick();


    BlendingN blending;
    high_resolution_timer hrTimer;

    //std::unique_ptr<geometric_primitive> geometric_primitives[8];
    std::unique_ptr<geometric_cube> geometric_cubes[8];
    std::unique_ptr<geometric_cylinder> geometric_cylinders[8];
    std::unique_ptr<geometric_sphere> geometric_spheres[8];
    std::unique_ptr<geometric_capsule> geometric_capsules[8];

    sprite* create_sprite(const wchar_t* filename);

    void SetSprite(int index, sprite* s);

    void ToggleDebugDraw() { debugDrawEnabled = !debugDrawEnabled; }
    bool IsDebugDrawEnabled() const { return debugDrawEnabled; }

    ID3D11Device* get_device() const { return device.Get(); } // optional (useful)
    ID3D11DeviceContext* get_context() const { return immediate_context.Get(); }
    std::unique_ptr<static_mesh> static_meshes[8];
    std::unique_ptr<skinned_mesh> skinned_meshes[8];
    framework(HWND hwnd);
    ~framework();

    framework(const framework&) = delete;
    framework& operator=(const framework&) = delete;
    framework(framework&&) noexcept = delete;
    framework& operator=(framework&&) noexcept = delete;

    int run()
    {
        MSG msg{};

        if (!initialize())
        {
            return 0;
        }

#ifdef USE_IMGUI
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 14.0f, nullptr, glyphRangesJapanese);
        ImGui_ImplWin32_Init(hwnd);
        ImGui_ImplDX11_Init(device.Get(), immediate_context.Get());
        ImGui::StyleColorsDark();
#endif

        while (WM_QUIT != msg.message)
        {
            if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            else
            {
                tictoc.tick();
                calculate_frame_stats();
                update(tictoc.time_interval());
                render(tictoc.time_interval());
            }
        }

#ifdef USE_IMGUI
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
#endif

        BOOL fullscreen{};
        swap_chain->GetFullscreenState(&fullscreen, 0);
        if (fullscreen)
        {
            swap_chain->SetFullscreenState(FALSE, 0);
        }

        return uninitialize() ? static_cast<int>(msg.wParam) : 0;
    }

    LRESULT CALLBACK handle_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
    {
#ifdef USE_IMGUI
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) { return true; }
#endif
        switch (msg)
        {
        case WM_PAINT:
        {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);

            EndPaint(hwnd, &ps);
        }
        break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        case WM_CREATE:
            break;
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE)
            {
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }
            break;
        case WM_ENTERSIZEMOVE:
            tictoc.stop();
            break;
        case WM_EXITSIZEMOVE:
            tictoc.start();
            break;
        default:
            return DefWindowProc(hwnd, msg, wparam, lparam);
        }
        return 0;
    }
    bool initialize();

    void DrawDebugLine(float x1, float y1, float x2, float y2,
        float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f);

    void DrawDebugCircle(float cx, float cy, float radius,
        float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f);

    void DrawDebugText(const char* text, float x, float y,
        float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f);

    Input inputs;
    float spriteX = 0.0f;
    float spriteY = 0.0f;
    void update(float elapsed_time);
    void render(float elapsed_time);
    bool uninitialize();
    high_resolution_timer tictoc;
    bool debugDrawEnabled = true;
private:
   
   
   
    void LoadSpriteFromFile(int spriteIndex);
    void CreateNewSprite(int spriteIndex);
    void ToggleVisibility(int spriteIndex);
    void wireframe();
    void CreateCube();
    void DeleteCube();
    void CreateCylinder();
    void DeleteCylinder();
    void CreateSphere();
    void DeleteSphere();
    void CreateCapsule();
    void DeleteCapsule();
    Microsoft::WRL::ComPtr<ID3D11Device> device;

    float slidervalue = 0.5f;
    float bgcolor[4] = { 0.2f, 0.2f, 0.2f, 1.0f };
    scene_constants data{};
    float lightDir[3];
    bool spriteVisible[8];
    bool static_mesh_visible[8];
    bool wireframeEnabled = true;
    DirectX::XMFLOAT4 camera_position = { 0.0f, -10.0f, 0.0f, 1.0f };
    //float spriteColor[4] = { sprites[0]->r, sprites[0]->g, sprites[0]->b, sprites[0]->a };

    uint32_t frames{ 0 };
    float elapsed_time{ 0.0f };
    void calculate_frame_stats()
    {
        if (++frames, (tictoc.time_stamp() - elapsed_time) >= 1.0f)
        {
            float fps = static_cast<float>(frames);
            std::wostringstream outs;
            outs.precision(6);
            outs << APPLICATION_NAME << L" : FPS : " << fps << L" / " << L"Frame Time : " << 1000.0f / fps << L" (ms)";
            SetWindowTextW(hwnd, outs.str().c_str());

            frames = 0;
            elapsed_time += 1.0f;
        }
    }
};