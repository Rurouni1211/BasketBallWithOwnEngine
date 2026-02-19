#pragma once
#pragma once
#include <d3d11.h>
#include <directxmath.h>
#include <vector>
#include <wrl.h>

using namespace std;

class sprite_batch {
public:
    ID3D11VertexShader* vertex_shader = nullptr; 
    ID3D11PixelShader* pixel_shader = nullptr; 
    ID3D11InputLayout* input_layout = nullptr; 
    ID3D11Buffer* vertex_buffer = nullptr; 
    ID3D11ShaderResourceView* shader_resoource_view = nullptr;
    D3D11_TEXTURE2D_DESC texture2d_desc;

 /*   Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> input_layout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_buffer;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resoource_view;*/

    //wstring OpenFile();

    float angel;

    float movex = 500.0f;
    float movey = 350.0f;
    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
  

    void render(ID3D11DeviceContext* immediate_context, float dx, float dy, float dw, float dh, float r, float g, float b, float a, float angle, float sx, float sy, float sw, float sh);
   

    sprite_batch(ID3D11Device* device, const wchar_t* filename, size_t max_sprites);
    ~sprite_batch();

    struct vertex
    {
        DirectX::XMFLOAT3 position;
        DirectX::XMFLOAT4 color;
        DirectX::XMFLOAT2 texcoord;
    };


    const size_t max_vertices;
    std::vector<vertex> vertices;

    void begin(ID3D11DeviceContext* immediate_context);
    void end(ID3D11DeviceContext* immediate_context);
};