#include "framework.h"
#include <commdlg.h>

//std::unique_ptr<geometric_cube> geometric_cubes[1] = { nullptr };

framework::framework(HWND hwnd) : hwnd(hwnd), blending(nullptr) {
}

bool framework::initialize() {
    blending = BlendingN(device.Get());
    for (int i = 0; i < 8; ++i) {
        sprites[i] = nullptr;
        spriteVisible[i] = true;
        /* static_meshes[i] = nullptr;
           static_mesh_visible[i] = true; */
    }
    lightDir[0] = /*data.light_direction.x*/ 10.0f;
    lightDir[1] = /*data.light_direction.y*/ -8.0f;
    lightDir[2] = /*data.light_direction.z*/ 10.0f;

    HRESULT hr{ S_OK };
    UINT create_device_flags{ 0 };
#ifdef _DEBUG
    create_device_flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    D3D_FEATURE_LEVEL feature_levels{ D3D_FEATURE_LEVEL_11_0 };
    DXGI_SWAP_CHAIN_DESC swap_chain_desc{};
    swap_chain_desc.BufferCount = 1;
    swap_chain_desc.BufferDesc.Width = SCREEN_WIDTH;
    swap_chain_desc.BufferDesc.Height = SCREEN_HEIGHT;
    swap_chain_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_chain_desc.BufferDesc.RefreshRate.Numerator = 60;
    swap_chain_desc.BufferDesc.RefreshRate.Denominator = 1;
    swap_chain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_chain_desc.OutputWindow = hwnd;
    swap_chain_desc.SampleDesc.Count = 1;
    swap_chain_desc.SampleDesc.Quality = 0;
    swap_chain_desc.Windowed = !FULLSCREEN;

    hr = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, create_device_flags,
        &feature_levels, 1, D3D11_SDK_VERSION, &swap_chain_desc,
        &swap_chain, device.GetAddressOf(), NULL, immediate_context.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // Initialize blending with the correct device
    blending = BlendingN(device.Get());

    ID3D11Texture2D* back_buffer{};
    hr = swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<LPVOID*>(&back_buffer));
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    hr = device.Get()->CreateRenderTargetView(back_buffer, NULL, &render_target_view);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    back_buffer->Release();

    D3D11_DEPTH_STENCIL_DESC depth_stencil_desc{};
    depth_stencil_desc.DepthEnable = TRUE;
    depth_stencil_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth_stencil_desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    hr = device->CreateDepthStencilState(&depth_stencil_desc, &blending.depth_stencil_states[0]);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    Microsoft::WRL::ComPtr<ID3D11Texture2D>  depth_stencil_buffer{};
    D3D11_TEXTURE2D_DESC texture2d_desc{};
    texture2d_desc.Width = SCREEN_WIDTH;
    texture2d_desc.Height = SCREEN_HEIGHT;
    texture2d_desc.MipLevels = 1;
    texture2d_desc.ArraySize = 1;
    texture2d_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    texture2d_desc.SampleDesc.Count = 1;
    texture2d_desc.SampleDesc.Quality = 0;
    texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
    texture2d_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    texture2d_desc.CPUAccessFlags = 0;
    texture2d_desc.MiscFlags = 0;
    hr = device.Get()->CreateTexture2D(&texture2d_desc, NULL, &depth_stencil_buffer);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    D3D11_DEPTH_STENCIL_VIEW_DESC depth_stencil_view_desc{};
    depth_stencil_view_desc.Format = texture2d_desc.Format;
    depth_stencil_view_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    depth_stencil_view_desc.Texture2D.MipSlice = 0;
    hr = device.Get()->CreateDepthStencilView(depth_stencil_buffer.Get(), &depth_stencil_view_desc, &depth_stencil__view);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    D3D11_SAMPLER_DESC sampler_desc;
    sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler_desc.MipLODBias = 0;
    sampler_desc.MaxAnisotropy = 16;
    sampler_desc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    sampler_desc.BorderColor[0] = 0;
    sampler_desc.BorderColor[1] = 0;
    sampler_desc.BorderColor[2] = 0;
    sampler_desc.BorderColor[3] = 0;
    sampler_desc.MinLOD = 0;
    sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;
    hr = device.Get()->CreateSamplerState(&sampler_desc, &sampler_states[0]);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    hr = device.Get()->CreateSamplerState(&sampler_desc, &sampler_states[1]);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    sampler_desc.Filter = D3D11_FILTER_ANISOTROPIC;
    hr = device.Get()->CreateSamplerState(&sampler_desc, &sampler_states[2]);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = sizeof(scene_constants);
    buffer_desc.Usage = D3D11_USAGE_DEFAULT;
    buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    buffer_desc.CPUAccessFlags = 0;
    buffer_desc.MiscFlags = 0;
    buffer_desc.StructureByteStride = 0;
    hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer[0].GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    D3D11_RASTERIZER_DESC rasterizer_desc{};
    rasterizer_desc.FillMode = D3D11_FILL_SOLID;
    rasterizer_desc.CullMode = D3D11_CULL_BACK;
    rasterizer_desc.FrontCounterClockwise = TRUE;
    rasterizer_desc.DepthBias = 0;
    rasterizer_desc.DepthBiasClamp = 0;
    rasterizer_desc.SlopeScaledDepthBias = 0;
    rasterizer_desc.DepthClipEnable = TRUE;
    rasterizer_desc.ScissorEnable = FALSE;
    rasterizer_desc.MultisampleEnable = FALSE;
    rasterizer_desc.AntialiasedLineEnable = FALSE;
    hr = device->CreateRasterizerState(&rasterizer_desc, rasterizer_states[0].GetAddressOf());

    rasterizer_desc.FillMode = D3D11_FILL_WIREFRAME;
    rasterizer_desc.CullMode = D3D11_CULL_BACK;
    rasterizer_desc.AntialiasedLineEnable = TRUE;
    hr = device->CreateRasterizerState(&rasterizer_desc, rasterizer_states[1].GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    rasterizer_desc.FillMode = D3D11_FILL_WIREFRAME;
    rasterizer_desc.CullMode = D3D11_CULL_NONE;
    rasterizer_desc.AntialiasedLineEnable = TRUE;
    hr = device->CreateRasterizerState(&rasterizer_desc, rasterizer_states[2].GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    rasterizer_desc.FillMode = D3D11_FILL_SOLID;
    rasterizer_desc.CullMode = D3D11_CULL_NONE;
    rasterizer_desc.AntialiasedLineEnable = FALSE;
    hr = device->CreateRasterizerState(&rasterizer_desc, rasterizer_states[3].GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    //D3D11_VIEWPORT viewport{};
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = static_cast<float>(SCREEN_WIDTH);
    viewport.Height = static_cast<float>(SCREEN_HEIGHT);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    immediate_context.Get()->RSSetViewports(1, &viewport);

    //D3D11_VIEWPORT viewport1{};
    viewport1.TopLeftX = 0;
    viewport1.TopLeftY = 0;
    viewport1.Width = static_cast<float>(SCREEN_WIDTH);
    viewport1.Height = static_cast<float>(SCREEN_HEIGHT);
    viewport1.MinDepth = 0.0f;
    viewport1.MaxDepth = 1.0f;
    immediate_context.Get()->RSSetViewports(1, &viewport1);
    for (int i = 0; i < 8; ++i) {
        sprite_batches[i] = nullptr;
    }

    /*Get the sprite data*/
    for (int i = 0; i < 8; ++i) {
        sprites[i] = nullptr;
        sprite_batches[i] = nullptr;
        spriteVisible[i] = true;
    }



    ///*Get the sprite batch*/
    //sprite_batches[0] = new sprite_batch(device.Get(), L"R:\\projects\\C++\\EngineTest\\EngineTestAgain\\ILTD-Engine\\resources\\player-sprites.png", 2048);

    //static_meshes[0] = std::make_unique<static_mesh>(device.Get(), L".\\resources\\Mr.Incredible\\Mr.Incredible.obj");
    ////skinned_meshes[0] = std::make_unique<skinned_mesh>(device.Get(), ".\\resources\\plantune.fbx", true);
    //skinned_meshes[0] = make_unique<skinned_mesh>(device.Get(), ".\\resources\\nico.fbx");
    //skinned_meshes[0]->append_animation(".\\resources\\AimTest\\AimTest.fbx", 0);
    //OutputDebugStringW(L"[Engine] about to call on_initialized\n");
    //CreateCube();
#ifdef USE_IMGUI
    // initialize() may be called directly by a game instead of framework::run().
    // Initialize ImGui here so the Properties window works in both cases.
    if (ImGui::GetCurrentContext() == nullptr)
        ImGui::CreateContext();
    ImGui::GetIO().Fonts->AddFontFromFileTTF(
        "C:\\Windows\\Fonts\\consola.ttf", 14.0f, nullptr, glyphRangesJapanese);
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device.Get(), immediate_context.Get());
    ImGui::StyleColorsDark();
#endif

    OutputDebugStringW(L"[FIX V4] framework::initialize complete\n");
    return true;
}

/*
    /////////////////////////////////////////
    Load The Sprite from Local Computer
*/
void framework::LoadSpriteFromFile(int spriteIndex) {
    if (spriteIndex < 0 || spriteIndex >= 8) return;
    OPENFILENAME ofn;
    wchar_t szFile[260];
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.lpstrFile[0] = '\0';
    ofn.nMaxFile = _countof(szFile);
    ofn.lpstrFilter = L"Image Files\0*.jpg;*.png;*.bmp\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    // Display the Open dialog box
    if (GetOpenFileName(&ofn) == TRUE) {
        // Load the selected file into the sprite
        delete sprites[spriteIndex]; // Delete the old sprite if any
        sprites[spriteIndex] = new sprite(device.Get(), ofn.lpstrFile);
        if (sprites[spriteIndex])
        {
            sprites[spriteIndex]->angel = 0.0f;
            sprites[spriteIndex]->visible = true;
            sprites[spriteIndex]->fontAtlas = (spriteIndex == 7);
            spriteVisible[spriteIndex] = true;
        }
        std::wstringstream ws;
        ws << L"Loaded sprite from file: " << ofn.lpstrFile << L" into index " << spriteIndex << L"\n";
        OutputDebugString(ws.str().c_str());
    }
    else {
        OutputDebugString(L"GetOpenFileName failed or was canceled.\n");
    }

}

void framework::update(float elapsed_time) {

    //    // --- INPUT ---
    //    inputs.Update();
    //
    //    // If sprite exists, start from its current position (so it doesn't desync)
    //    if (sprites[0])
    //    {
    //        spriteX = sprites[0]->movex;
    //        spriteY = sprites[0]->movey;
    //    }
    //
    //    float speed = 300.0f * elapsed_time; // framerate-independent movement
    //
    //    if (inputs.IsKeyDown(VK_LEFT))  spriteX -= speed;
    //    if (inputs.IsKeyDown(VK_RIGHT)) spriteX += speed;
    //    if (inputs.IsKeyDown(VK_UP))    spriteY -= speed; // NOTE: screen Y usually goes downwards
    //    if (inputs.IsKeyDown(VK_DOWN))  spriteY += speed;
    //
    //    // apply back to sprite used by render()
    //    if (sprites[0])
    //    {
    //        sprites[0]->movex = spriteX;
    //        sprites[0]->movey = spriteY;
    //}

        // In framework::update() or in main loop before g_Engine->tick()

    if (GetAsyncKeyState('F') & 1) {  // 'D' for Debug toggle (press once = toggle)
        ToggleDebugDraw();
        //OutputDebugStringW(debugDrawEnabled ? L"Debug DRAW ON\n" : L"Debug DRAW OFF\n");
    }

    wireframe();
#ifdef USE_IMGUI
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
#endif

#ifdef USE_IMGUI
#pragma message("Using ImGui code")
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);
    ImGui::Begin("Sprite Properties", nullptr, ImGuiWindowFlags_None);

    for (int i = 0; i < 8; ++i)
    {
        ImGui::PushID(i);
        ImGui::Separator();
        ImGui::Text("Sprite slot %d%s", i, (i == 7) ? " (font/HUD)" : "");

        sprite* spr = sprites[i];
        if (spr)
        {
            ImGui::DragFloat2("Position", &spr->movex, 1.0f, -2000.0f, 4000.0f);
            ImGui::DragFloat2("Size", &spr->width, 1.0f, 1.0f, 4000.0f);
            ImGui::DragFloat("Angle", &spr->angel, 0.01f, -6.28318f, 6.28318f);
            ImGui::ColorEdit4("Tint", &spr->r);
            ImGui::Checkbox("Visible", &spr->visible);

            if (i == 7)
            {
                ImGui::Checkbox("Font atlas", &spr->fontAtlas);
                ImGui::TextWrapped("Font atlases are linked through slot 7 but are not drawn as a full image. Game HUD text uses this sprite in on_render_overlay.");
            }

            if (ImGui::Button("Replace texture"))
                LoadSpriteFromFile(i);

            ImGui::SameLine();
            if (ImGui::Button("Delete"))
            {
                delete sprites[i];
                sprites[i] = nullptr;
                spriteVisible[i] = false;
            }
        }
        else
        {
            if (ImGui::Button("Load texture"))
                LoadSpriteFromFile(i);
        }

        ImGui::PopID();
    }

    ImGui::Separator();
    if (sprite_batches[0]) {
        ImGui::Text("Rotation##sprite_batches[0]");
        ImGui::DragFloat("Angel##sprite_batches[0]", &sprite_batches[0]->angel, 1.0f, 1000.0f);
        ImGui::ColorEdit4("Color Picker##sprite_batches[0]", &sprite_batches[0]->r);
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(320, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(200, 200), ImGuiCond_FirstUseEver);
    ImGui::Begin("Camera");
    ImGui::Text("Adjust Camera Position:");
    ImGui::Separator();  // Optional: adds a line separator in the GUI.

    if (geometric_cubes[0] || geometric_cylinders[0] || geometric_spheres[0] || geometric_capsules[0] || static_meshes[0] || skinned_meshes[0]) {
        // Camera X control
        ImGui::Text("X - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraX", &geometric_cubes[0]->cameraEyeX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraX", &geometric_cylinders[0]->cameraEyeX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraX", &geometric_spheres[0]->cameraEyeX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraX", &geometric_capsules[0]->cameraEyeX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraX", &static_meshes[0]->cameraEyeX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraX", &skinned_meshes[0]->cameraEyeX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();
        // Ensure controls are on the same line
        ImGui::SameLine();
        // Camera Y control
        ImGui::Text("Y - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraY", &geometric_cubes[0]->cameraEyeY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraY", &geometric_cylinders[0]->cameraEyeY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraY", &geometric_spheres[0]->cameraEyeY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraY", &geometric_capsules[0]->cameraEyeY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraY", &static_meshes[0]->cameraEyeY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraY", &skinned_meshes[0]->cameraEyeY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();
        // Ensure controls are on the same line
        ImGui::SameLine();
        // Camera Z control
        ImGui::Text("Z - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraZ", &geometric_cubes[0]->cameraEyeZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraZ", &geometric_cylinders[0]->cameraEyeZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraZ", &geometric_spheres[0]->cameraEyeZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraZ", &geometric_capsules[0]->cameraEyeZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraZ", &static_meshes[0]->cameraEyeZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraZ", &skinned_meshes[0]->cameraEyeZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();

        ImGui::Text("Camera Focus");
        ImGui::Separator();
        ImGui::Text("X - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraFocusX", &geometric_cubes[0]->cameraFocusX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraFocusX", &geometric_cylinders[0]->cameraFocusX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraFocusX", &geometric_spheres[0]->cameraFocusX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraFocusX", &geometric_capsules[0]->cameraFocusX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraFocusX", &static_meshes[0]->cameraFocusX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraFocusX", &skinned_meshes[0]->cameraFocusX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();
        // Ensure controls are on the same line
        ImGui::SameLine();
        // Camera Y control
        ImGui::Text("Y - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraFocusY", &geometric_cubes[0]->cameraFocusY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraFocusY", &geometric_cylinders[0]->cameraFocusY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraFocusY", &geometric_spheres[0]->cameraFocusY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraFocusY", &geometric_capsules[0]->cameraFocusY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraFocusY", &static_meshes[0]->cameraFocusY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraFocusY", &skinned_meshes[0]->cameraFocusY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();
        // Ensure controls are on the same line
        ImGui::SameLine();
        // Camera Z control
        ImGui::Text("Z - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraFocusZ", &geometric_cubes[0]->cameraFocusZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraFocusZ", &geometric_cylinders[0]->cameraFocusZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraFocusZ", &geometric_spheres[0]->cameraFocusZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraFocusZ", &geometric_capsules[0]->cameraFocusZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraFocusZ", &static_meshes[0]->cameraFocusZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraFocusZ", &skinned_meshes[0]->cameraFocusZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();

        ImGui::Text("Camera Up");
        ImGui::Separator();
        ImGui::Text("X - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraUpX", &geometric_cubes[0]->cameraUpX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraUpX", &geometric_cylinders[0]->cameraUpX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraUpX", &geometric_spheres[0]->cameraUpX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraUpX", &geometric_capsules[0]->cameraUpX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraUpX", &static_meshes[0]->cameraUpX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraUpX", &skinned_meshes[0]->cameraUpX, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();
        // Ensure controls are on the same line
        ImGui::SameLine();
        // Camera Y control
        ImGui::Text("Y - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraUpY", &geometric_cubes[0]->cameraUpY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraUpY", &geometric_cylinders[0]->cameraUpY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraUpY", &geometric_spheres[0]->cameraUpY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraUpY", &geometric_capsules[0]->cameraUpY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraUpY", &static_meshes[0]->cameraUpY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraUpY", &skinned_meshes[0]->cameraUpY, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();
        // Ensure controls are on the same line
        ImGui::SameLine();
        // Camera Z control
        ImGui::Text("Z - Value:"); ImGui::SameLine();
        ImGui::PushItemWidth(100);
        if (geometric_cubes[0]) ImGui::DragFloat("##CameraUpZ", &geometric_cubes[0]->cameraUpZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_cylinders[0]) ImGui::DragFloat("##CameraUpZ", &geometric_cylinders[0]->cameraUpZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_spheres[0]) ImGui::DragFloat("##CameraUpZ", &geometric_spheres[0]->cameraUpZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (geometric_capsules[0]) ImGui::DragFloat("##CameraUpZ", &geometric_capsules[0]->cameraUpZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (static_meshes[0]) ImGui::DragFloat("##CameraUpZ", &static_meshes[0]->cameraUpZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        if (skinned_meshes[0]) ImGui::DragFloat("##CameraUpZ", &skinned_meshes[0]->cameraUpZ, 0.1f, -1000.0f, 1000.0f, "%.1f");
        ImGui::PopItemWidth();

        /* scene_constants data{};
           ImGui::Text("Light");
           ImGui::DragFloat("Direction X", &data.light_direction.x, 0.1f, 1000.0f, 1.0f, "%.2f");
           ImGui::DragFloat("Direction Y", &data.light_direction.y, 0.1f, 1000.0f, 1.0f, "%.2f");
           ImGui::DragFloat("Direction Z", &data.light_direction.z, 0.01f, -1.0f, 1.0f, "%.2f");
           ImGui::End(); */

        scene_constants data{};
        //lightDir[3] = { data.light_direction.x, data.light_direction.y, data.light_direction.z };
        ImGui::SliderFloat3("Light Direction", lightDir, -10.0f, 10.0f);
        // Update the light direction in the constant buffer
        /* data.light_direction = DirectX::XMFLOAT4(lightDir[0], lightDir[1], lightDir[2], 1.0f);
           immediate_context->UpdateSubresource(constant_buffer[0].Get(), 0, nullptr, &data, 0, 0);*/
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(320, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);
    /*Background color*/
    ImGui::Begin("Color Picker and Blending");
    ImGui::ColorPicker4("Color Picker", bgcolor);
    /*Blending States*/
    ImGui::Text("Blending");
    if (ImGui::BeginCombo("Blend state", blending.items[blending.current_blend])) {
        for (int n = 0; n < BlendingN::BLEND_STATE_MAX; n++) {
            const bool is_selected = (blending.current_blend == n);
            if (ImGui::Selectable(blending.items[n], is_selected))
                blending.current_blend = static_cast<BlendingN::BLEND_STATE>(n);
            if (is_selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(350, 15), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);
    ImGui::Begin("Shape");
    ImGui::Text("Cube");
    if (geometric_cubes[0]) {
        ImGui::DragFloat3("Scale##Cube", &geometric_cubes[0]->scale.x);
        ImGui::DragFloat3("Rotation##Cube", &geometric_cubes[0]->rotation.x);
        ImGui::DragFloat3("Translation##Cube", &geometric_cubes[0]->translation.x);
    }
    if (ImGui::Button("Create Cube")) {
        CreateCube();
    }
    if (ImGui::Button("Delete Cube")) {
        DeleteCube();
    }

    ImGui::Separator();
    ImGui::Text("Cylinder");
    if (geometric_cylinders[0]) {
        ImGui::DragFloat3("Scale##cylinder", &geometric_cylinders[0]->scale.x);
        ImGui::DragFloat3("Rotation##cylinder", &geometric_cylinders[0]->rotation.x);
        ImGui::DragFloat3("Translation##clylinder", &geometric_cylinders[0]->translation.x);
    }
    if (ImGui::Button("Create Cylinder")) {
        CreateCylinder();
    }
    if (ImGui::Button("Delete Cylinder")) {
        DeleteCylinder();
    }

    ImGui::Separator();
    ImGui::Text("Sphere");
    if (geometric_spheres[0]) {
        ImGui::DragFloat3("Scale##Sphere", &geometric_spheres[0]->scale.x);
        ImGui::DragFloat3("Rotation##Sphere", &geometric_spheres[0]->rotation.x);
        ImGui::DragFloat3("Translation##Sphere", &geometric_spheres[0]->translation.x);
    }
    if (ImGui::Button("Create Sphere")) {
        CreateSphere();
    }
    if (ImGui::Button("Delete Sphere")) {
        DeleteSphere();
    }

    ImGui::Separator();
    ImGui::Text("Capusle");
    if (geometric_capsules[0]) {
        ImGui::DragFloat3("Scale##Capusle", &geometric_capsules[0]->scale.x);
        ImGui::DragFloat3("Rotation##Capusle", &geometric_capsules[0]->rotation.x);
        ImGui::DragFloat3("Translation##Capusle", &geometric_capsules[0]->translation.x);
    }
    if (ImGui::Button("Create Capusle")) {
        CreateCapsule();
    }
    if (ImGui::Button("Delete Capusle")) {
        DeleteCapsule();
    }
    ImGui::Separator();
    ImGui::Text("Enable the wireframe by pressing 5 key");

    ImGui::End();

    if (static_meshes[0] || skinned_meshes[0]) {
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);
        ImGui::Begin("static_mesh", nullptr, ImGuiWindowFlags_None);
        ImGui::DragFloat3("static_mesh Scale", &static_meshes[0]->scale.x);
        ImGui::DragFloat3("static_mesh Rotation", &static_meshes[0]->rotation.x);
        ImGui::DragFloat3("static_mesh Translation", &static_meshes[0]->translation.x);
        ImGui::SliderFloat3("static_mesh Light Direction", lightDir, -10.0f, 10.0f);
        ImGui::ColorPicker4("static_mesh Color", &static_meshes[0]->bg_color.x);
        ImGui::Checkbox(("Show static mesh " + std::to_string(0)).c_str(), &static_mesh_visible[0]);

        ImGui::Separator();
        ImGui::DragFloat3("skinned_mesh Scale", &skinned_meshes[0]->scale.x);
        ImGui::DragFloat3("skinned_mesh Rotation", &skinned_meshes[0]->rotation.x);
        ImGui::DragFloat3("skinned_mesh Translation", &skinned_meshes[0]->translation.x);
        ImGui::SliderFloat3("skinned_mesh Light Direction", lightDir, -10.0f, 10.0f);
        ImGui::ColorPicker4("skinned_mesh Color", &skinned_meshes[0]->bg_color.x);
        ImGui::End();
    }
    //ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_FirstUseEver);
    //ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);
    //ImGui::Begin("animation", nullptr, ImGuiWindowFlags_None);
    //
    //ImGui::Text("Select Animation");
    //if (ImGui::BeginCombo("Animations", skinned_meshes[0]->available_animations[skinned_meshes[0]->current_animation].c_str())) {
    //    for (int n = 0; n < skinned_meshes[0]->available_animations.size(); n++) {
    //        bool is_selected = (skinned_meshes[0]->current_animation == n);
    //        if (ImGui::Selectable(skinned_meshes[0]->available_animations[n].c_str(), is_selected)) {
    //            skinned_meshes[0]->current_animation = n;
    //            skinned_meshes[0]->play_animation(skinned_meshes[0]->available_animations[n]); // Play the selected animation
    //        }
    //        if (is_selected) {
    //            ImGui::SetItemDefaultFocus();
    //        }
    //    }
    //    ImGui::EndCombo();
    //}
    //static bool loop = true;
    //static bool play = true;
    //ImGui::Checkbox("Loop", &loop);
    //// Add logic in your update function to loop the animation if this is true.
    //if (ImGui::Button("Play")) {
    //    play = true;
    //    skinned_meshes[0]->play_animation(skinned_meshes[0]->available_animations[skinned_meshes[0]->current_animation]);
    //}
    //ImGui::SameLine();
    //if (ImGui::Button("Pause")) {
    //    play = false;
    //    // You may want to add a function to pause the animation.
    //}
    //ImGui::SameLine();
    //if (ImGui::Button("Stop")) {
    //    play = false;
    //    // Add logic to stop the animation, possibly setting the current frame to the beginning.
    //}
    //ImGui::End();

#endif
}

/*
    /////////////////////////////////
    TO Create Wireframe when Pressed 5
*/
void framework::wireframe() {
    if (GetAsyncKeyState('5') & 1) {
        wireframeEnabled = !wireframeEnabled;
    }
}

void framework::CreateCube() {
    if (!geometric_cubes[0]) {
        geometric_cubes[0] = std::make_unique<geometric_cube>(device.Get());
    }
}

void framework::DeleteCube() {
    geometric_cubes[0].reset();
}

void framework::CreateCylinder() {
    if (!geometric_cylinders[0]) {
        geometric_cylinders[0] = std::make_unique<geometric_cylinder>(device.Get());
        OutputDebugString(L"Created new geometric_cylinder\n");
    }
    else {
        OutputDebugString(L"geometric_cylinder already exists\n");
    }
}

void framework::DeleteCylinder() {
    if (geometric_cylinders[0]) {
        geometric_cylinders[0].reset();
        OutputDebugString(L"Deleted geometric_cylinder\n");
    }
    else {
        OutputDebugString(L"No geometric_cylinder to delete\n");
    }
}

void framework::CreateSphere() {
    if (!geometric_spheres[0]) {
        geometric_spheres[0] = std::make_unique<geometric_sphere>(device.Get());
        OutputDebugString(L"Created new geometric_sphere\n");
    }
    else {
        OutputDebugString(L"geometric_sphere already exists\n");
    }
}

void framework::DeleteSphere() {
    if (geometric_spheres[0]) {
        geometric_spheres[0].reset();
        OutputDebugString(L"Deleted geometric_sphere\n");
    }
    else {
        OutputDebugString(L"No geometric_sphere to delete\n");
    }
}

void framework::CreateCapsule() {
    if (!geometric_capsules[0]) {
        geometric_capsules[0] = std::make_unique<geometric_capsule>(device.Get());
        OutputDebugString(L"Created new geometric_capsule\n");
    }
    else {
        OutputDebugString(L"geometric_capsule already exists\n");
    }
}

void framework::DeleteCapsule() {
    if (geometric_capsules[0]) {
        geometric_capsules[0].reset();
        OutputDebugString(L"Deleted geometric_capsule\n");
    }
    else {
        OutputDebugString(L"No geometric_capsule to delete\n");
    }
}

void framework::render(float elapsed_time)
{
    int linkedSpriteCount = 0;
    for (int i = 0; i < 8; ++i)
        if (sprites[i]) ++linkedSpriteCount;

    // FIX V4 build probe:
    // RED   = this framework.cpp is running, but no sprite reached the engine slots.
    // GREEN = sprites reached the slots, but the sprite draw path is failing.
    // BLUE  = this replacement framework.cpp is NOT the file being compiled/linked.
    float clearColor[4] =
    {
        linkedSpriteCount == 0 ? 0.85f : 0.05f,
        linkedSpriteCount == 0 ? 0.03f : 0.45f,
        0.03f,
        1.0f
    };

    static bool probePrinted = false;
    if (!probePrinted)
    {
        probePrinted = true;
        wchar_t message[160]{};
        swprintf_s(message, L"[FIX V4] framework::render active; linked sprites = %d\n", linkedSpriteCount);
        OutputDebugStringW(message);
    }

    immediate_context->ClearRenderTargetView(render_target_view.Get(), clearColor);
    immediate_context->ClearDepthStencilView(depth_stencil__view.Get(),
        D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    immediate_context->OMSetRenderTargets(1, render_target_view.GetAddressOf(), depth_stencil__view.Get());

    D3D11_VIEWPORT vp = { 0, 0, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT, 0.0f, 1.0f };
    immediate_context->RSSetViewports(1, &vp);

    immediate_context->OMSetBlendState(blending.blend_states[blending.current_blend].Get(), nullptr, 0xFFFFFFFF);
    immediate_context->PSSetSamplers(0, 1, sampler_states[1].GetAddressOf()); // linear sampling usually better


    blending.SetBlendState(immediate_context.Get(), BlendingN::ALPHA);
    blending.SetTransparentDepth(immediate_context.Get());
    // Always use SOLID state for 2D sprites
    immediate_context->RSSetState(rasterizer_states[3].Get()); // solid, no cull
    //OutputDebugStringW(L"[Engine render] Starting frame\n");
    // ─── Draw ALL normal sprites (only once!) ───
    for (int i = 0; i < 8; ++i)
    {
        sprite* spr = sprites[i];
        if (!spr || !spriteVisible[i] || !spr->visible)
            continue;

        // Slot 7 is conventionally the font atlas. Keep it linked in Properties,
        // but do not draw the entire atlas as a normal image.
        if (i == 7 && spr->fontAtlas)
            continue;

        spr->render(immediate_context.Get(),
            spr->movex, spr->movey,
            spr->width, spr->height,
            spr->r, spr->g, spr->b, spr->a,
            spr->angel,
            spr->sourceX, spr->sourceY, spr->sourceWidth, spr->sourceHeight);
    }
    //OutputDebugStringW(L"[Engine render] Before sprite loop (skipping 0+1)\n");
    // ─── Debug overlay (after normal sprites) ───
    if (IsDebugDrawEnabled())
    {
        // Still use solid state for debug
        immediate_context->RSSetState(rasterizer_states[3].Get());

        sprite* hoop = sprites[1];  // slot 1: hoop
        sprite* ball = sprites[2];  // slot 2: player/throw ball

        if (ball && hoop && ball->visible && hoop->visible)
        {
            // Center points (adjust if your sprite pivot isn't center)
            float bx = ball->movex + ball->width * 0.5f;
            float by = ball->movey + ball->height * 0.5f;
            float hx = hoop->movex + hoop->width * 0.5f;
            float hy = hoop->movey + hoop->height * 0.45f;

            // Aiming line (yellow)
            DrawDebugLine(bx, by, hx, hy, 1.0f, 1.0f, 0.0f, 0.7f);

            // Ball collision radius (green)
            DrawDebugCircle(bx, by, 40.0f, 0.0f, 1.0f, 0.0f, 0.8f);

            // Scoring trigger zone (red)
            float triggerRadius = 60.0f; // ← match your BallSystem::scoreRadius + ballRadius
            DrawDebugCircle(hx, hy, triggerRadius, 1.0f, 0.3f, 0.3f, 0.6f);

            // Trigger active text
            float dx = bx - hx;
            float dy = by - hy;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < triggerRadius + 20.0f)
            {
                DrawDebugText("TRIGGER ACTIVE", hx - 80, hy - 100, 1.0f, 0.0f, 1.0f, 1.0f);
            }
        }
    }
    // Draw game HUD after the engine has cleared and rendered normal sprites,
    // but before Present(). This fixes HUD/text being erased by the next clear.
    if (render_overlay_callback)
        render_overlay_callback(*this, immediate_context.Get());

#ifdef USE_IMGUI
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
#endif

    blending.SetNormalDepth(immediate_context.Get());
    swap_chain->Present(1, 0); // vsync on = smoother
}


void framework::ToggleVisibility(int spriteIndex) {
    if (spriteIndex >= 0 && spriteIndex < 8 && sprites[spriteIndex] != nullptr) {
        sprites[spriteIndex]->visible = !sprites[spriteIndex]->visible;
        spriteVisible[spriteIndex] = sprites[spriteIndex]->visible;

    }
    if (spriteIndex >= 0 && spriteIndex < 8 && static_meshes[spriteIndex] != nullptr) {
        static_meshes[spriteIndex]->visible = !static_meshes[spriteIndex]->visible;
    }
}

void framework::CreateNewSprite(int spriteIndex) {
    if (spriteIndex < 0 || spriteIndex >= 8) return;
    // Use LoadSpriteFromFile method to load the new sprite
    LoadSpriteFromFile(spriteIndex);
    if (sprites[spriteIndex]) {
        spriteVisible[spriteIndex] = true;  // Ensure the sprite is visible after loading
    }
}

bool framework::uninitialize() {
#ifdef USE_IMGUI
    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
#endif

    for (int i = 0; i < 8; ++i) {
        delete sprites[i];
        sprites[i] = nullptr;

        delete sprite_batches[i];
        sprite_batches[i] = nullptr;
    }
    return true;
}


sprite* framework::create_sprite(const wchar_t* filename) {
    // This creates the sprite using the engine's device
    OutputDebugStringW(L"[Engine] create_sprite called with: ");
    OutputDebugStringW(filename);
    OutputDebugStringW(L"\n");
    return new sprite(device.Get(), filename);
}


void framework::SetRenderOverlayCallback(
    std::function<void(framework&, ID3D11DeviceContext*)> callback)
{
    render_overlay_callback = callback;
    OutputDebugStringW(L"[FIX V4] overlay callback registered\n");
}


void framework::SetSprite(int index, sprite* s) {
    wchar_t buf[256];
    swprintf_s(buf, L"[Engine] SetSprite index=%d ptr=%p\n", index, s);
    OutputDebugStringW(buf);
    if (index >= 0 && index < 8) {
        // Do not delete the object when the same pointer is assigned again.
        if (sprites[index] != s)
        {
            delete sprites[index];
            sprites[index] = s;
        }
        spriteVisible[index] = (s != nullptr);
        if (s)
            s->visible = true;
    }
}
void framework::tick()
{
    tictoc.tick();
    calculate_frame_stats();

    float dt = tictoc.time_interval();
    update(dt);
    render(dt);
}

framework::~framework()
{
    // If run() didn’t call uninitialize(), we do it here.
    // uninitialize() deletes sprites[] and sprite_batches[].
    // NOTE: Those destructors may Release() D3D objects, so do this BEFORE releasing device/context.


#ifdef USE_IMGUI
    // If you initialized ImGui backends, uncomment these:
    // ImGui_ImplDX11_Shutdown();
    // ImGui_ImplWin32_Shutdown();
    // ImGui::DestroyContext();
#endif

    // Make sure pipeline releases any bound references (SRVs, samplers, RTVs, etc.)
    if (immediate_context)
    {
        immediate_context->ClearState();
        immediate_context->Flush();
    }

    // Release views first
    depth_stencil__view.Reset();
    render_target_view.Reset();

    // Release your state objects (ComPtrs)
    for (auto& s : sampler_states) s.Reset();
    for (auto& r : rasterizer_states) r.Reset();
    for (auto& c : constant_buffer) c.Reset();

    // If blending holds ComPtrs, it's fine. If it holds raw pointers, free them there.

    // Release swap chain then context/device
    swap_chain.Reset();
    immediate_context.Reset();
    device.Reset();
}


// Simple colored line (no thickness control, but good enough for debug)
void framework::DrawDebugLine(
    float x1,
    float y1,
    float x2,
    float y2,
    float r,
    float g,
    float b,
    float a)
{
    sprite* lineSprite = sprites[6];

    if (!lineSprite)
        return;

    const float dx = x2 - x1;
    const float dy = y2 - y1;

    const float length =
        std::sqrt(dx * dx + dy * dy);

    if (length < 1.0f)
        return;

    // sprite::render uses radians, not degrees.
    const float angle =
        std::atan2(dy, dx);

    const float thickness = 8.0f;

    const float centerX =
        (x1 + x2) * 0.5f;

    const float centerY =
        (y1 + y2) * 0.5f;

    // render() expects the unrotated rectangle's top-left position.
    const float drawX =
        centerX - length * 0.5f;

    const float drawY =
        centerY - thickness * 0.5f;

    lineSprite->movex = drawX;
    lineSprite->movey = drawY;
    lineSprite->width = length;
    lineSprite->height = thickness;
    lineSprite->angel = angle;

    lineSprite->render(
        immediate_context.Get(),
        drawX,
        drawY,
        length,
        thickness,
        r,
        g,
        b,
        a,
        angle,
        0.0f,
        0.0f,
        0.0f,
        0.0f);
}

// Circle approximation using multiple line segments
void framework::DrawDebugCircle(float cx, float cy, float radius,
    float r, float g, float b, float a)
{
    const int segments = 32;
    float prevX = cx + radius;
    float prevY = cy;

    for (int i = 1; i <= segments; ++i)
    {
        float theta = 2.0f * 3.14159f * i / segments;
        float x = cx + radius * cosf(theta);
        float y = cy + radius * sinf(theta);

        DrawDebugLine(prevX, prevY, x, y, r, g, b, a);

        prevX = x;
        prevY = y;
    }
}

// Very basic text using sprite font (if you have textout implemented)
void framework::DrawDebugText(const char* text, float x, float y,
    float r, float g, float b, float a)
{
    if (sprites[7]) { // slot 7 is the linked font atlas
        sprites[7]->textout(immediate_context.Get(), text, x, y, 24, 24, r, g, b, a);
    }
    // Or skip text for now if textout not ready
}


sprite* framework::GetSprite(int index) const
{
    if (index >= 0 && index < 8)
    {
        return sprites[index];
    }
    return nullptr;
}