#include <windows.h>
#include "framework.h"
#include "sprite.h"
#include "Input.h"
#include "Game.h"

framework* g_Engine = nullptr;
static Game gGame;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

static LARGE_INTEGER gFreq{};
static LARGE_INTEGER gPrev{};

static float GetDeltaTime()
{
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);

    double dt = static_cast<double>(now.QuadPart - gPrev.QuadPart) /
        static_cast<double>(gFreq.QuadPart);
    gPrev = now;

    if (dt < 0.0) dt = 0.0;
    if (dt > 0.033) dt = 0.033;
    return static_cast<float>(dt);
}

static sprite* CreateAndLinkSprite(
    framework& eng,
    int slot,
    const wchar_t* texture,
    float x,
    float y,
    float width,
    float height,
    bool fontAtlas = false)
{
    sprite* spr = eng.create_sprite(texture);
    if (!spr)
        return nullptr;

    spr->movex = x;
    spr->movey = y;
    spr->width = width;
    spr->height = height;
    spr->angel = 0.0f;
    spr->r = 1.0f;
    spr->g = 1.0f;
    spr->b = 1.0f;
    spr->a = 1.0f;
    spr->visible = true;
    spr->fontAtlas = fontAtlas;

    // The engine owns the sprite after it is linked to a property slot.
    eng.SetSprite(slot, spr);
    return spr;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"MyGameWindow";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Basket Shooter (Stages 1-4)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1280,
        720,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    g_Engine = new framework(hwnd);
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(g_Engine));

    g_Engine->on_initialized = [&](framework& eng)
        {
            // Property-slot layout:
            // 0 = background, 1 = hoop, 2 = basketball, 7 = font atlas/HUD.
            CreateAndLinkSprite(eng, Game::SLOT_BACKGROUND,
                L"Data\\sprite\\bg.jpg", 0.0f, 0.0f, 1280.0f, 720.0f);

            CreateAndLinkSprite(eng, Game::SLOT_HOOP,
                L"Data\\sprite\\hoop.png", 930.0f, 110.0f, 185.0f, 185.0f);

            CreateAndLinkSprite(eng, Game::SLOT_BALL,
                L"Data\\sprite\\ball.png", 175.0f, 565.0f, 96.0f, 96.0f);

            CreateAndLinkSprite(eng, Game::SLOT_FONT,
                L"Data\\font\\font.png", 0.0f, 0.0f, 0.0f, 0.0f, true);

            gGame.Init(eng);

            // HUD text is now rendered by the ILTD engine after its normal sprite pass
            // and before Present(), so score/leaderboard text cannot be cleared away.
            eng.on_render_overlay = [&](framework& engine, ID3D11DeviceContext* ctx)
                {
                    gGame.RenderHUD(engine, ctx);
                };
        };

    if (!g_Engine->initialize())
    {
        delete g_Engine;
        g_Engine = nullptr;
        return 0;
    }

    Input input;
    input.Init();

    QueryPerformanceFrequency(&gFreq);
    QueryPerformanceCounter(&gPrev);

    MSG msg{};
    bool running = true;

    while (running)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                running = false;
                break;
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (!running)
            break;

        input.Update();
        const float dt = GetDeltaTime();
        gGame.Update(dt, input, *g_Engine);

        // One render path only. The engine clears, draws property-linked sprites,
        // draws the HUD callback, and presents the frame.
        g_Engine->tick();
    }

    g_Engine->uninitialize();
    delete g_Engine;
    g_Engine = nullptr;

    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    framework* engine = reinterpret_cast<framework*>(
        GetWindowLongPtr(hwnd, GWLP_USERDATA));

    if (engine)
        return engine->handle_message(hwnd, uMsg, wParam, lParam);

    if (uMsg == WM_DESTROY)
    {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}