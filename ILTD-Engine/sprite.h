#pragma once
#include <d3d11.h>
#include <directxmath.h>
#include <vector>
#include <wrl.h>
#include <string>

using namespace std;
using namespace  Microsoft::WRL;

class sprite {
public:
    /*ID3D11VertexShader* vertex_shader;
    ID3D11PixelShader* pixel_shader;
    ID3D11InputLayout* input_layout;
    ID3D11Buffer* vertex_buffer;
    ID3D11ShaderResourceView* shader_resoource_view;*/
    D3D11_TEXTURE2D_DESC texture2d_desc;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> input_layout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_buffer;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resoource_view;

    //wstring OpenFile();

    float angel;

    // Engine-facing sprite properties. The framework renderer reads these directly.
    float movex = 500.0f;
    float movey = 350.0f;
    float width = 200.0f;
    float height = 200.0f;

    // Optional source rectangle for sprite sheets. Zero width/height means full texture.
    float sourceX = 0.0f;
    float sourceY = 0.0f;
    float sourceWidth = 0.0f;
    float sourceHeight = 0.0f;

    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
    bool visible = true;
    bool fontAtlas = false;


    void render(ID3D11DeviceContext* immediate_context, float dx, float dy, float dw, float dh, float r, float g, float b, float a, float angle, float sx, float sy, float sw, float sh);
    void textout(ID3D11DeviceContext* immediate_context, std::string s, float x, float y, float w, float h, float r, float g, float b, float a);


    sprite(ID3D11Device* device, const wchar_t* filename);
    ~sprite();

    struct vertex
    {
        DirectX::XMFLOAT3 position;
        DirectX::XMFLOAT4 color;
        DirectX::XMFLOAT2 texcoord;
    };
};