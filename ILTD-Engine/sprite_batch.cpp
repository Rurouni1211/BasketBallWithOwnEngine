// sprite_batch.cpp  (FULL, not cut)
//
// Fixes (same style as your working sprite.cpp):
// 1) Loads sprite_batch_vs.cso / sprite_batch_ps.cso using EXE directory (no CWD issues)
// 2) Uses _wfopen_s to avoid narrow/wide path issues
// 3) Adds clear debug output showing EXACT shader paths used
// 4) Fixes render order: sprite_batch::render() only BUILDS vertices, end() uploads + binds + Draw()
// 5) Avoids drawing before vertex data exists
// 6) Safer Release() checks in destructor

#include "sprite_batch.h"
#include "misc.h"

#include <WICTextureLoader.h>

#include <sstream>
#include <iostream>
#include <filesystem>
#include <memory>
#include <cmath>
#include <vector>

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
    if (a.back() == L'\\' || a.back() == L'/') return a + b;
    return a + L"\\" + b;
}

static void DebugOutW(const std::wstring& s)
{
    OutputDebugStringW(s.c_str());
}

// --------------------------------------------
// sprite_batch
// --------------------------------------------
sprite_batch::sprite_batch(ID3D11Device* device, const wchar_t* filename, size_t max_sprites)
    : max_vertices(max_sprites * 6)
{
    HRESULT hr{ S_OK };

    // Dynamic VB for batched quads (6 verts per sprite)
    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = static_cast<UINT>(sizeof(vertex) * max_vertices);
    buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    buffer_desc.MiscFlags = 0;
    buffer_desc.StructureByteStride = 0;

    hr = device->CreateBuffer(&buffer_desc, nullptr, &vertex_buffer);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // Debug: current working directory (FYI only)
    std::wstring workingDirectory = std::filesystem::current_path().wstring();
    DebugOutW(L"Current working directory: " + workingDirectory + L"\n");

    // --------------------------------------------
    // Load compiled shader objects (.cso) from EXE dir
    // --------------------------------------------
    std::wstring exeDir = GetExeDir();
    std::wstring vsPathW = JoinPath(exeDir, L"sprite_batch_vs.cso");
    std::wstring psPathW = JoinPath(exeDir, L"sprite_batch_ps.cso");

    DebugOutW(L"EXE dir: " + exeDir + L"\n");
    DebugOutW(L"SpriteBatch VS CSO path: " + vsPathW + L"\n");
    DebugOutW(L"SpriteBatch PS CSO path: " + psPathW + L"\n");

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

    std::unique_ptr<unsigned char[]> cso_data =
        std::make_unique<unsigned char[]>(static_cast<size_t>(cso_sz));
    fread(cso_data.get(), static_cast<size_t>(cso_sz), 1, fp);
    fclose(fp);

    hr = device->CreateVertexShader(cso_data.get(), static_cast<SIZE_T>(cso_sz), nullptr, &vertex_shader);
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
        &input_layout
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

    std::unique_ptr<unsigned char[]> cso_data1 =
        std::make_unique<unsigned char[]>(static_cast<size_t>(cso_sz1));
    fread(cso_data1.get(), static_cast<size_t>(cso_sz1), 1, fp1);
    fclose(fp1);

    hr = device->CreatePixelShader(cso_data1.get(), static_cast<SIZE_T>(cso_sz1), nullptr, &pixel_shader);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // --------------------------------------------
    // Load texture using WIC
    // --------------------------------------------
    ID3D11Resource* resource{};
    hr = DirectX::CreateWICTextureFromFile(device, filename, &resource, &shader_resoource_view);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    ID3D11Texture2D* texture2d{};
    hr = resource->QueryInterface<ID3D11Texture2D>(&texture2d);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    texture2d->GetDesc(&texture2d_desc);

    texture2d->Release();
    resource->Release();
}

// Build ONE sprite worth of vertices (6 verts) into the batch.
// DO NOT Draw() here. end() will upload + draw once.
void sprite_batch::render(
    ID3D11DeviceContext* immediate_context,
    float dx, float dy, float dw, float dh,
    float r, float g, float b, float a,
    float angle,
    float sx, float sy, float sw, float sh
)
{
    (void)immediate_context; // not needed here (batch build only)

    // We need viewport size to convert screen -> NDC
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

    // Texture coords
    // If sw/sh are 0, use full texture.
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;

    if (sw > 0.0f && sh > 0.0f)
    {
        u0 = sx / static_cast<float>(texture2d_desc.Width);
        v0 = sy / static_cast<float>(texture2d_desc.Height);
        u1 = (sx + sw) / static_cast<float>(texture2d_desc.Width);
        v1 = (sy + sh) / static_cast<float>(texture2d_desc.Height);
    }

    // Safety: donft overflow batch
    if (vertices.size() + 6 > max_vertices)
    {
        // You can auto-flush here if you want, but for now assert to catch it.
        _ASSERT_EXPR(false, "sprite_batch buffer overflow (too many sprites between begin/end)");
        return;
    }

    // Two triangles (triangle list)
    vertices.push_back({ { x0, y0, 0.0f }, { r, g, b, a }, { u0, v0 } });
    vertices.push_back({ { x1, y1, 0.0f }, { r, g, b, a }, { u1, v0 } });
    vertices.push_back({ { x2, y2, 0.0f }, { r, g, b, a }, { u0, v1 } });

    vertices.push_back({ { x2, y2, 0.0f }, { r, g, b, a }, { u0, v1 } });
    vertices.push_back({ { x1, y1, 0.0f }, { r, g, b, a }, { u1, v0 } });
    vertices.push_back({ { x3, y3, 0.0f }, { r, g, b, a }, { u1, v1 } });
}

void sprite_batch::begin(ID3D11DeviceContext* immediate_context)
{
    vertices.clear();

    // Set shaders now (keeps it similar to sprite.cpp style)
    immediate_context->VSSetShader(vertex_shader, nullptr, 0);
    immediate_context->PSSetShader(pixel_shader, nullptr, 0);

    // Bind SRV now (ok to also re-bind in end())
    immediate_context->PSSetShaderResources(0, 1, &shader_resoource_view);

    // Input layout (needed before draw)
    immediate_context->IASetInputLayout(input_layout);
}

void sprite_batch::end(ID3D11DeviceContext* immediate_context)
{
    HRESULT hr{ S_OK };

    const size_t vertex_count = vertices.size();
    if (vertex_count == 0) return;

    _ASSERT_EXPR(vertex_count <= max_vertices, "sprite_batch buffer overflow (vertex_count > max_vertices)");

    // Upload vertices
    D3D11_MAPPED_SUBRESOURCE mapped_subresource{};
    hr = immediate_context->Map(vertex_buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    vertex* dst = reinterpret_cast<vertex*>(mapped_subresource.pData);
    if (dst)
    {
        memcpy_s(
            dst,
            max_vertices * sizeof(vertex),
            vertices.data(),
            vertex_count * sizeof(vertex)
        );
    }

    immediate_context->Unmap(vertex_buffer, 0);

    // Bind pipeline state
    UINT stride{ sizeof(vertex) };
    UINT offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, &vertex_buffer, &stride, &offset);
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    immediate_context->IASetInputLayout(input_layout);

    immediate_context->VSSetShader(vertex_shader, nullptr, 0);
    immediate_context->PSSetShader(pixel_shader, nullptr, 0);

    // Bind SRV BEFORE draw (important)
    immediate_context->PSSetShaderResources(0, 1, &shader_resoource_view);

    // Draw once
    immediate_context->Draw(static_cast<UINT>(vertex_count), 0);
}

sprite_batch::~sprite_batch()
{
    if (shader_resoource_view) { shader_resoource_view->Release(); shader_resoource_view = nullptr; }
    if (pixel_shader) { pixel_shader->Release();          pixel_shader = nullptr; }
    if (input_layout) { input_layout->Release();          input_layout = nullptr; }
    if (vertex_shader) { vertex_shader->Release();         vertex_shader = nullptr; }
    if (vertex_buffer) { vertex_buffer->Release();         vertex_buffer = nullptr; }
}
