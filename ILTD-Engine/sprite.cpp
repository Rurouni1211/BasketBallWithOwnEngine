// sprite.cpp  (FULL, not cut)
// Fixes:
// 1) Loads sprite_vs.cso / sprite_ps.cso using EXE directory (no CWD issues)
// 2) Fixes reversed filesystem::exists logic (keeps robust fopen checks)
// 3) Fixes render order: Map/Unmap + bind SRV BEFORE Draw()
// 4) Uses _wfopen_s to avoid narrow/wide path issues
// 5) Adds clear debug output showing EXACT shader paths used

#include "sprite.h"
#include "misc.h"

#include <sstream>
#include <WICTextureLoader.h>
#include <iostream>
#include <filesystem>
#include <memory>
#include <cmath>

#include <windows.h>

// --------------------------------------------
// Helpers: EXE directory + path join
// --------------------------------------------
static std::wstring GetExeDir()
{
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);

    wchar_t* lastSlash = wcsrchr(path, L'\\');
    if (lastSlash) *lastSlash = 0;

    return std::wstring(path);
}

static std::wstring JoinPath(const std::wstring& a, const std::wstring& b)
{
    if (a.empty()) return b;
    if (!a.empty() && (a.back() == L'\\' || a.back() == L'/')) return a + b;
    return a + L"\\" + b;
}

static void DebugOutW(const std::wstring& s)
{
    OutputDebugStringW(s.c_str());
}

sprite::sprite(ID3D11Device* device, const wchar_t* filename)
{
    HRESULT hr{ S_OK };

    // Basic quad, triangle strip
    vertex vertices[] = {
        {{-1.0f, +1.0f, 0.0f}, {1, 1, 1, 1}, {0, 0}},
        {{+1.0f, +1.0f, 0.0f}, {1, 0, 0, 1}, {1, 0}},
        {{-1.0f, -1.0f, 0.0f}, {0, 1, 0, 1}, {0, 1}},
        {{+1.0f, -1.0f, 0.0f}, {0, 0, 1, 1}, {1, 1}},
    };

    // Vertex buffer
    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = sizeof(vertices);
    buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    buffer_desc.MiscFlags = 0;
    buffer_desc.StructureByteStride = 0;

    D3D11_SUBRESOURCE_DATA subresource_data{};
    subresource_data.pSysMem = vertices;
    subresource_data.SysMemPitch = 0;
    subresource_data.SysMemSlicePitch = 0;

    hr = device->CreateBuffer(&buffer_desc, &subresource_data, vertex_buffer.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // Debug: current working directory (FYI only)
    std::wstring workingDirectory = std::filesystem::current_path().wstring();
    DebugOutW(L"Current working directory: " + workingDirectory + L"\n");

    // --------------------------------------------
    // Load compiled shader objects (.cso)
    // Use EXE directory so it always works.
    // --------------------------------------------
    std::wstring exeDir = GetExeDir();
    std::wstring vsPathW = JoinPath(exeDir, L"sprite_vs.cso");
    std::wstring psPathW = JoinPath(exeDir, L"sprite_ps.cso");

    DebugOutW(L"EXE dir: " + exeDir + L"\n");
    DebugOutW(L"Vertex shader CSO path: " + vsPathW + L"\n");
    DebugOutW(L"Pixel shader CSO path: " + psPathW + L"\n");

    // ---- Vertex Shader ----
    FILE* fp = nullptr;
    _wfopen_s(&fp, vsPathW.c_str(), L"rb");
    if (!fp)
    {
        MessageBoxW(nullptr, (L"Vertex Shader CSO file not found:\n" + vsPathW).c_str(), L"Error", MB_OK);
        DebugOutW(L"Error: Vertex Shader CSO file not found:\n" + vsPathW + L"\n");
        exit(EXIT_FAILURE);
    }

    fseek(fp, 0, SEEK_END);
    long cso_sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    std::unique_ptr<unsigned char[]> cso_data = std::make_unique<unsigned char[]>(static_cast<size_t>(cso_sz));
    fread(cso_data.get(), static_cast<size_t>(cso_sz), 1, fp);
    fclose(fp);

    hr = device->CreateVertexShader(cso_data.get(), static_cast<SIZE_T>(cso_sz), nullptr, vertex_shader.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // Input layout
    D3D11_INPUT_ELEMENT_DESC input_element_desc[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
         D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},

        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
         D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},

        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
         D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };

    hr = device->CreateInputLayout(
        input_element_desc,
        _countof(input_element_desc),
        cso_data.get(),
        static_cast<SIZE_T>(cso_sz),
        input_layout.GetAddressOf()
    );
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // ---- Pixel Shader ----
    FILE* fp1 = nullptr;
    _wfopen_s(&fp1, psPathW.c_str(), L"rb");
    if (!fp1)
    {
        MessageBoxW(nullptr, (L"Pixel Shader CSO file not found:\n" + psPathW).c_str(), L"Error", MB_OK);
        DebugOutW(L"Error: Pixel Shader CSO file not found:\n" + psPathW + L"\n");
        exit(EXIT_FAILURE);
    }

    fseek(fp1, 0, SEEK_END);
    long cso_sz1 = ftell(fp1);
    fseek(fp1, 0, SEEK_SET);

    std::unique_ptr<unsigned char[]> cso_data1 = std::make_unique<unsigned char[]>(static_cast<size_t>(cso_sz1));
    fread(cso_data1.get(), static_cast<size_t>(cso_sz1), 1, fp1);
    fclose(fp1);

    hr = device->CreatePixelShader(cso_data1.get(), static_cast<SIZE_T>(cso_sz1), nullptr, pixel_shader.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // --------------------------------------------
    // Load texture using WIC
    // --------------------------------------------
    Microsoft::WRL::ComPtr<ID3D11Resource> resource{};
    hr = DirectX::CreateWICTextureFromFile(device, filename, &resource, shader_resoource_view.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2d{};
    hr = resource->QueryInterface<ID3D11Texture2D>(&texture2d);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
    texture2d->GetDesc(&texture2d_desc);
}

void sprite::render(
    ID3D11DeviceContext* immediate_context,
    float dx, float dy, float dw, float dh,
    float r, float g, float b, float a,
    float angle,
    float sx, float sy, float sw, float sh
)
{
    // Get viewport for screen size
    D3D11_VIEWPORT viewport{};
    UINT num_viewports{ 1 };
    immediate_context->RSGetViewports(&num_viewports, &viewport);

    // Screen-space corners
    float x0{ dx };
    float y0{ dy };

    float x1{ dx + dw };
    float y1{ dy };

    float x2{ dx };
    float y2{ dy + dh };

    float x3{ dx + dw };
    float y3{ dy + dh };

    // Rotate around center
    auto rotate = [](float& x, float& y, float cx, float cy, float angleRadians)
        {
            x -= cx;
            y -= cy;

            float cosv = std::cos(angleRadians);
            float sinv = std::sin(angleRadians);

            float tx = x;
            float ty = y;

            x = cosv * tx + -sinv * ty;
            y = sinv * tx + cosv * ty;

            x += cx;
            y += cy;
        };

    float cx = dx + dw * 0.5f;
    float cy = dy + dh * 0.5f;

    rotate(x0, y0, cx, cy, angle);
    rotate(x1, y1, cx, cy, angle);
    rotate(x2, y2, cx, cy, angle);
    rotate(x3, y3, cx, cy, angle);

    // Convert to NDC (-1..1)
    x0 = 2.0f * x0 / viewport.Width - 1.0f;
    y0 = 1.0f - 2.0f * y0 / viewport.Height;

    x1 = 2.0f * x1 / viewport.Width - 1.0f;
    y1 = 1.0f - 2.0f * y1 / viewport.Height;

    x2 = 2.0f * x2 / viewport.Width - 1.0f;
    y2 = 1.0f - 2.0f * y2 / viewport.Height;

    x3 = 2.0f * x3 / viewport.Width - 1.0f;
    y3 = 1.0f - 2.0f * y3 / viewport.Height;

    // Update vertex buffer BEFORE drawing
    HRESULT hr{ S_OK };
    D3D11_MAPPED_SUBRESOURCE mapped_subresource{};
    hr = immediate_context->Map(vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    vertex* v = reinterpret_cast<vertex*>(mapped_subresource.pData);
    if (v)
    {
        v[0].position = { x0, y0, 0.0f };
        v[1].position = { x1, y1, 0.0f };
        v[2].position = { x2, y2, 0.0f };
        v[3].position = { x3, y3, 0.0f };

        v[0].color = v[1].color = v[2].color = v[3].color = { r, g, b, a };

        // If you want sprite-sheet cropping, compute texcoords from sx,sy,sw,sh.
        // If sx/sy/sw/sh are all 0, fall back to full texture.
        if (sw > 0.0f && sh > 0.0f)
        {
            float u0 = sx / static_cast<float>(texture2d_desc.Width);
            float v0 = sy / static_cast<float>(texture2d_desc.Height);
            float u1 = (sx + sw) / static_cast<float>(texture2d_desc.Width);
            float v1 = (sy + sh) / static_cast<float>(texture2d_desc.Height);

            v[0].texcoord = { u0, v0 };
            v[1].texcoord = { u1, v0 };
            v[2].texcoord = { u0, v1 };
            v[3].texcoord = { u1, v1 };
        }
        else
        {
            v[0].texcoord = { 0.0f, 0.0f };
            v[1].texcoord = { 1.0f, 0.0f };
            v[2].texcoord = { 0.0f, 1.0f };
            v[3].texcoord = { 1.0f, 1.0f };
        }
    }

    immediate_context->Unmap(vertex_buffer.Get(), 0);

    // Bind SRV BEFORE draw
    ID3D11ShaderResourceView* srv = shader_resoource_view.Get();
    immediate_context->PSSetShaderResources(0, 1, &srv);


    // Set pipeline state
    UINT stride{ sizeof(vertex) };
    UINT offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    immediate_context->IASetInputLayout(input_layout.Get());
    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);

    // Draw LAST
    immediate_context->Draw(4, 0);
}

void sprite::textout(
    ID3D11DeviceContext* immediate_context,
    std::string s,
    float x, float y, float w, float h,
    float r, float g, float b, float a
)
{
    float sw = static_cast<float>(texture2d_desc.Width / 16);
    float sh = static_cast<float>(texture2d_desc.Height / 16);

    float carriage = 0.0f;
    for (const char c : s)
    {
        render(
            immediate_context,
            x + carriage, y, w, h,
            r, g, b, a,
            0.0f,
            sw * (c & 0x0F), sh * (c >> 4),
            sw, sh
        );
        carriage += w;
    }
}

sprite::~sprite()
{
}
