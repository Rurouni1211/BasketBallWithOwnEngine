#include "sprite.h"
#include "misc.h"

#include <WICTextureLoader.h>
#include <d3dcompiler.h>
#include <windows.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "d3dcompiler.lib")

namespace
{
    std::filesystem::path GetExeDirectory()
    {
        wchar_t path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return std::filesystem::current_path();

        return std::filesystem::path(path).parent_path();
    }

    void DebugLine(const std::wstring& text)
    {
        OutputDebugStringW((text + L"\n").c_str());
    }

    HRESULT CompileEmbeddedShader(
        const char* source,
        const char* entryPoint,
        const char* target,
        ID3DBlob** byteCode)
    {
        if (!source || !entryPoint || !target || !byteCode)
            return E_INVALIDARG;

        UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
        flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
        flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
#endif

        Microsoft::WRL::ComPtr<ID3DBlob> errors;
        const HRESULT hr = D3DCompile(
            source,
            std::strlen(source),
            nullptr,
            nullptr,
            nullptr,
            entryPoint,
            target,
            flags,
            0,
            byteCode,
            errors.GetAddressOf());

        if (FAILED(hr) && errors)
        {
            OutputDebugStringA("[sprite] Shader compile error:\n");
            OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
            OutputDebugStringA("\n");
        }

        return hr;
    }

    std::vector<std::filesystem::path> BuildTextureCandidates(const wchar_t* filename)
    {
        std::vector<std::filesystem::path> candidates;
        if (!filename || !*filename)
            return candidates;

        const std::filesystem::path requested(filename);
        const std::filesystem::path exeDir = GetExeDirectory();
        const std::filesystem::path cwd = std::filesystem::current_path();

        candidates.push_back(requested);
        candidates.push_back(cwd / requested);
        candidates.push_back(exeDir / requested);
        candidates.push_back(exeDir.parent_path() / requested);
        candidates.push_back(exeDir.parent_path().parent_path() / requested);
        candidates.push_back(exeDir.parent_path().parent_path().parent_path() / requested);

        return candidates;
    }

    HRESULT LoadTextureFromCandidates(
        ID3D11Device* device,
        const wchar_t* filename,
        ID3D11Resource** resource,
        ID3D11ShaderResourceView** srv)
    {
        if (!device || !resource || !srv)
            return E_INVALIDARG;

        *resource = nullptr;
        *srv = nullptr;

        HRESULT lastError = HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        for (const auto& candidate : BuildTextureCandidates(filename))
        {
            std::error_code ec;
            const auto absolute = std::filesystem::absolute(candidate, ec).lexically_normal();
            if (ec || !std::filesystem::exists(absolute, ec) || ec)
                continue;

            DebugLine(L"[sprite] Trying texture: " + absolute.wstring());
            lastError = DirectX::CreateWICTextureFromFile(
                device,
                absolute.c_str(),
                resource,
                srv);

            if (SUCCEEDED(lastError))
            {
                DebugLine(L"[sprite] Loaded texture: " + absolute.wstring());
                return S_OK;
            }
        }

        std::wstringstream message;
        message << L"[sprite] Could not load texture: "
                << (filename ? filename : L"<null>")
                << L" (HRESULT 0x" << std::hex << static_cast<unsigned long>(lastError) << L")";
        DebugLine(message.str());
        return lastError;
    }

    HRESULT CreateMissingTexture(
        ID3D11Device* device,
        ID3D11Resource** resource,
        ID3D11ShaderResourceView** srv)
    {
        // Bright magenta/black checkerboard: if this appears, rendering works but the file path is wrong.
        const std::uint32_t pixels[4] = {
            0xFFFF00FFu, 0xFF101010u,
            0xFF101010u, 0xFFFF00FFu
        };

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = 2;
        desc.Height = 2;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initialData{};
        initialData.pSysMem = pixels;
        initialData.SysMemPitch = sizeof(std::uint32_t) * 2;

        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        HRESULT hr = device->CreateTexture2D(&desc, &initialData, texture.GetAddressOf());
        if (FAILED(hr))
            return hr;

        hr = device->CreateShaderResourceView(texture.Get(), nullptr, srv);
        if (FAILED(hr))
            return hr;

        *resource = texture.Detach();
        return S_OK;
    }
}

sprite::sprite(ID3D11Device* device, const wchar_t* filename)
    : angel(0.0f)
{
    texture2d_desc = {};

    if (!device)
    {
        OutputDebugStringW(L"[sprite] Constructor received a null D3D device.\n");
        return;
    }

    static constexpr char VertexShaderSource[] = R"(
struct VSInput
{
    float3 position : POSITION;
    float4 color    : COLOR;
    float2 texcoord : TEXCOORD;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float4 color    : COLOR;
    float2 texcoord : TEXCOORD;
};

VSOutput main(VSInput input)
{
    VSOutput output;
    output.position = float4(input.position, 1.0f);
    output.color = input.color;
    output.texcoord = input.texcoord;
    return output;
}
)";

    static constexpr char PixelShaderSource[] = R"(
Texture2D spriteTexture : register(t0);
SamplerState spriteSampler : register(s0);

struct PSInput
{
    float4 position : SV_POSITION;
    float4 color    : COLOR;
    float2 texcoord : TEXCOORD;
};

float4 main(PSInput input) : SV_TARGET
{
    return spriteTexture.Sample(spriteSampler, input.texcoord) * input.color;
}
)";

    Microsoft::WRL::ComPtr<ID3DBlob> vertexByteCode;
    HRESULT hr = CompileEmbeddedShader(
        VertexShaderSource,
        "main",
        "vs_5_0",
        vertexByteCode.GetAddressOf());
    if (FAILED(hr))
    {
        MessageBoxW(nullptr, L"The embedded sprite vertex shader failed to compile.", L"Sprite error", MB_OK | MB_ICONERROR);
        return;
    }

    hr = device->CreateVertexShader(
        vertexByteCode->GetBufferPointer(),
        vertexByteCode->GetBufferSize(),
        nullptr,
        vertex_shader.GetAddressOf());
    if (FAILED(hr))
        return;

    const D3D11_INPUT_ELEMENT_DESC inputElements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    hr = device->CreateInputLayout(
        inputElements,
        static_cast<UINT>(std::size(inputElements)),
        vertexByteCode->GetBufferPointer(),
        vertexByteCode->GetBufferSize(),
        input_layout.GetAddressOf());
    if (FAILED(hr))
        return;

    Microsoft::WRL::ComPtr<ID3DBlob> pixelByteCode;
    hr = CompileEmbeddedShader(
        PixelShaderSource,
        "main",
        "ps_5_0",
        pixelByteCode.GetAddressOf());
    if (FAILED(hr))
    {
        MessageBoxW(nullptr, L"The embedded sprite pixel shader failed to compile.", L"Sprite error", MB_OK | MB_ICONERROR);
        return;
    }

    hr = device->CreatePixelShader(
        pixelByteCode->GetBufferPointer(),
        pixelByteCode->GetBufferSize(),
        nullptr,
        pixel_shader.GetAddressOf());
    if (FAILED(hr))
        return;

    const vertex initialVertices[4] = {
        { { -1.0f,  1.0f, 0.0f }, { 1, 1, 1, 1 }, { 0, 0 } },
        { {  1.0f,  1.0f, 0.0f }, { 1, 1, 1, 1 }, { 1, 0 } },
        { { -1.0f, -1.0f, 0.0f }, { 1, 1, 1, 1 }, { 0, 1 } },
        { {  1.0f, -1.0f, 0.0f }, { 1, 1, 1, 1 }, { 1, 1 } }
    };

    D3D11_BUFFER_DESC bufferDesc{};
    bufferDesc.ByteWidth = sizeof(initialVertices);
    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initialData{};
    initialData.pSysMem = initialVertices;

    hr = device->CreateBuffer(&bufferDesc, &initialData, vertex_buffer.GetAddressOf());
    if (FAILED(hr))
        return;

    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    hr = LoadTextureFromCandidates(
        device,
        filename,
        resource.GetAddressOf(),
        shader_resoource_view.GetAddressOf());

    if (FAILED(hr))
    {
        shader_resoource_view.Reset();
        resource.Reset();
        hr = CreateMissingTexture(
            device,
            resource.GetAddressOf(),
            shader_resoource_view.GetAddressOf());
    }

    if (SUCCEEDED(hr) && resource)
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2D;
        if (SUCCEEDED(resource.As(&texture2D)) && texture2D)
            texture2D->GetDesc(&texture2d_desc);
    }
}

void sprite::render(
    ID3D11DeviceContext* immediate_context,
    float dx, float dy, float dw, float dh,
    float red, float green, float blue, float alpha,
    float angle,
    float sx, float sy, float sw, float sh)
{
    static bool firstRenderCall = true;
    if (firstRenderCall)
    {
        firstRenderCall = false;
        wchar_t message[512]{};
        swprintf_s(message,
            L"[FIX V3] sprite::render reached ctx=%p vb=%p layout=%p vs=%p ps=%p srv=%p size=(%.1f, %.1f)\n",
            immediate_context, vertex_buffer.Get(), input_layout.Get(), vertex_shader.Get(),
            pixel_shader.Get(), shader_resoource_view.Get(), dw, dh);
        OutputDebugStringW(message);
    }

    if (!immediate_context ||
        !vertex_buffer ||
        !input_layout ||
        !vertex_shader ||
        !pixel_shader ||
        !shader_resoource_view ||
        dw <= 0.0f || dh <= 0.0f)
    {
        return;
    }

    D3D11_VIEWPORT viewport{};
    UINT viewportCount = 1;
    immediate_context->RSGetViewports(&viewportCount, &viewport);
    if (viewportCount == 0 || viewport.Width <= 0.0f || viewport.Height <= 0.0f)
        return;

    float x0 = dx;
    float y0 = dy;
    float x1 = dx + dw;
    float y1 = dy;
    float x2 = dx;
    float y2 = dy + dh;
    float x3 = dx + dw;
    float y3 = dy + dh;

    const float centerX = dx + dw * 0.5f;
    const float centerY = dy + dh * 0.5f;
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);

    const auto rotatePoint = [centerX, centerY, cosine, sine](float& x, float& y)
    {
        const float localX = x - centerX;
        const float localY = y - centerY;
        x = centerX + cosine * localX - sine * localY;
        y = centerY + sine * localX + cosine * localY;
    };

    rotatePoint(x0, y0);
    rotatePoint(x1, y1);
    rotatePoint(x2, y2);
    rotatePoint(x3, y3);

    const auto toNdcX = [&viewport](float x) { return 2.0f * x / viewport.Width - 1.0f; };
    const auto toNdcY = [&viewport](float y) { return 1.0f - 2.0f * y / viewport.Height; };

    D3D11_MAPPED_SUBRESOURCE mapped{};
    const HRESULT mapResult = immediate_context->Map(
        vertex_buffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mapped);
    if (FAILED(mapResult) || !mapped.pData)
        return;

    vertex* vertices = static_cast<vertex*>(mapped.pData);
    vertices[0].position = { toNdcX(x0), toNdcY(y0), 0.0f };
    vertices[1].position = { toNdcX(x1), toNdcY(y1), 0.0f };
    vertices[2].position = { toNdcX(x2), toNdcY(y2), 0.0f };
    vertices[3].position = { toNdcX(x3), toNdcY(y3), 0.0f };

    const DirectX::XMFLOAT4 tint(red, green, blue, alpha);
    vertices[0].color = tint;
    vertices[1].color = tint;
    vertices[2].color = tint;
    vertices[3].color = tint;

    if (sw > 0.0f && sh > 0.0f && texture2d_desc.Width > 0 && texture2d_desc.Height > 0)
    {
        const float textureWidth = static_cast<float>(texture2d_desc.Width);
        const float textureHeight = static_cast<float>(texture2d_desc.Height);
        const float u0 = sx / textureWidth;
        const float v0 = sy / textureHeight;
        const float u1 = (sx + sw) / textureWidth;
        const float v1 = (sy + sh) / textureHeight;

        vertices[0].texcoord = { u0, v0 };
        vertices[1].texcoord = { u1, v0 };
        vertices[2].texcoord = { u0, v1 };
        vertices[3].texcoord = { u1, v1 };
    }
    else
    {
        vertices[0].texcoord = { 0.0f, 0.0f };
        vertices[1].texcoord = { 1.0f, 0.0f };
        vertices[2].texcoord = { 0.0f, 1.0f };
        vertices[3].texcoord = { 1.0f, 1.0f };
    }

    immediate_context->Unmap(vertex_buffer.Get(), 0);

    const UINT stride = sizeof(vertex);
    const UINT offset = 0;
    ID3D11Buffer* buffer = vertex_buffer.Get();
    ID3D11ShaderResourceView* textureView = shader_resoource_view.Get();

    immediate_context->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    immediate_context->IASetInputLayout(input_layout.Get());
    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);
    immediate_context->PSSetShaderResources(0, 1, &textureView);
    immediate_context->Draw(4, 0);
}

void sprite::textout(
    ID3D11DeviceContext* immediate_context,
    std::string text,
    float x,
    float y,
    float w,
    float h,
    float red,
    float green,
    float blue,
    float alpha)
{
    if (!immediate_context ||
        texture2d_desc.Width == 0 ||
        texture2d_desc.Height == 0)
    {
        return;
    }

    // Your font.png:
    // 128 x 72 pixels
    // 16 columns x 6 rows
    // Each character is 8 x 12 pixels
    constexpr int FONT_COLUMNS = 16;
    constexpr int FONT_ROWS = 6;
    constexpr int FIRST_CHARACTER = 32;
    constexpr int LAST_CHARACTER = 126;

    const float cellWidth =
        static_cast<float>(texture2d_desc.Width) /
        static_cast<float>(FONT_COLUMNS);

    const float cellHeight =
        static_cast<float>(texture2d_desc.Height) /
        static_cast<float>(FONT_ROWS);

    float cursorX = x;
    float cursorY = y;

    for (const char character : text)
    {
        if (character == '\n')
        {
            cursorX = x;
            cursorY += h;
            continue;
        }

        const unsigned char code =
            static_cast<unsigned char>(character);

        // Ignore unsupported characters.
        if (code < FIRST_CHARACTER || code > LAST_CHARACTER)
        {
            cursorX += w;
            continue;
        }

        // Space is the first blank cell.
        if (code == ' ')
        {
            cursorX += w;
            continue;
        }

        // The font atlas begins at ASCII 32, not ASCII 0.
        const int characterIndex =
            static_cast<int>(code) - FIRST_CHARACTER;

        const int column =
            characterIndex % FONT_COLUMNS;

        const int row =
            characterIndex / FONT_COLUMNS;

        const float sourceX =
            static_cast<float>(column) * cellWidth;

        const float sourceY =
            static_cast<float>(row) * cellHeight;

        render(
            immediate_context,
            cursorX,
            cursorY,
            w,
            h,
            red,
            green,
            blue,
            alpha,
            0.0f,
            sourceX,
            sourceY,
            cellWidth,
            cellHeight);

        cursorX += w;
    }
}

sprite::~sprite() = default;
