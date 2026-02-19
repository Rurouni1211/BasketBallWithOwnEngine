#include "geometric_primitive.h"
#include "shader.h"
#include "misc.h"
#include "vector"

geometric_primitive::geometric_primitive(ID3D11Device* device) {
   /* vertex vertices[24] = {}; 
     uint32_t indices[36] = {}; 

     uint32_t v_offset = 0;
     uint32_t i_offset = 0; 

     -z
     vertices[v_offset +0] = { {-0.5f, +0.5f, -0.5f}, {0, 0, -1.0f} };
     vertices[v_offset +1] = { {+0.5f, +0.5f, -0.5f}, {0, 0, -1.0f} };
     vertices[v_offset +2] = { {-0.5f, -0.5f, -0.5f}, {0, 0, -1.0f} };
     vertices[v_offset +3] = { {+0.5f, -0.5f, -0.5f}, {0, 0, -1.0f} };

     indices[i_offset+0] = v_offset+0;
     indices[i_offset+1] = v_offset+1;
     indices[i_offset+2] = v_offset+2;

     indices[i_offset+3] = v_offset+1;
     indices[i_offset+4] = v_offset+3;
     indices[i_offset+5] = v_offset+2;

     v_offset += 4; i_offset += 6; 

     z
     vertices[v_offset +0] = { {-0.5f, +0.5f, +0.5f}, {0, 0, +1.0f} };
     vertices[v_offset +1] = { {+0.5f, +0.5f, +0.5f}, {0, 0, +1.0f} };
     vertices[v_offset +2] = { {-0.5f, -0.5f, +0.5f}, {0, 0, +1.0f} };
     vertices[v_offset +3] = { {+0.5f, -0.5f, +0.5f}, {0, 0, +1.0f} };

     indices[i_offset + 0] = v_offset + 0;
     indices[i_offset + 1] = v_offset + 2;
     indices[i_offset + 2] = v_offset + 1;

     indices[i_offset + 3] = v_offset + 1;
     indices[i_offset + 4] = v_offset + 2;
     indices[i_offset + 5] = v_offset + 3;

     v_offset += 4; i_offset += 6;

     -x
     vertices[v_offset +0] = { {-0.5f, -0.5f, +0.5f}, {-1.0f, 0, 0} };
     vertices[v_offset +1] = { {-0.5f, +0.5f, +0.5f}, {-1.0f, 0, 0} };
     vertices[v_offset +2] = { {-0.5f, -0.5f, -0.5f}, {-1.0f, 0, 0} };
     vertices[v_offset+3] = { {-0.5f, +0.5f, -0.5f}, {-1.0f, 0, 0} };

     indices[i_offset + 0] = v_offset + 0;
     indices[i_offset + 1] = v_offset + 1;
     indices[i_offset + 2] = v_offset + 2;

     indices[i_offset + 3] = v_offset + 1;
     indices[i_offset + 4] = v_offset + 3;
     indices[i_offset + 5] = v_offset + 2;

     v_offset += 4; i_offset += 6;

     x
     vertices[v_offset +0] = { {+0.5f, -0.5f, +0.5f}, {+1.0f, 0, 0} };
     vertices[v_offset +1] = { {+0.5f, +0.5f, +0.5f}, {+1.0f, 0, 0} };
     vertices[v_offset +2] = { {+0.5f, -0.5f, -0.5f}, {+1.0f, 0, 0} };
     vertices[v_offset +3] = { {+0.5f, +0.5f, -0.5f}, {+1.0f, 0, 0} };

     indices[i_offset + 0] = v_offset + 0;
     indices[i_offset + 1] = v_offset + 2;
     indices[i_offset + 2] = v_offset + 1;

     indices[i_offset + 3] = v_offset + 1;
     indices[i_offset + 4] = v_offset + 2;
     indices[i_offset + 5] = v_offset + 3;

     v_offset += 4; i_offset += 6;

     -y
     vertices[v_offset + 0] = { {+0.5f, -0.5f, -0.5f}, {0, -1.0f, 0} };
     vertices[v_offset + 1] = { {+0.5f, -0.5f, +0.5f}, {0, -1.0f, 0} };
     vertices[v_offset + 2] = { {-0.5f, -0.5f, -0.5f}, {0, -1.0f, 0} };
     vertices[v_offset + 3] = { {-0.5f, -0.5f, +0.5f}, {0, -1.0f, 0} };

     indices[i_offset + 0] = v_offset + 0;
     indices[i_offset + 1] = v_offset + 1;
     indices[i_offset + 2] = v_offset + 2;

     indices[i_offset + 3] = v_offset + 1;
     indices[i_offset + 4] = v_offset + 3;
     indices[i_offset + 5] = v_offset + 2;

     v_offset += 4; i_offset += 6;

     y
     vertices[v_offset +0] = { {+0.5f, +0.5f, -0.5f}, {0, +1.0f, 0} };
     vertices[v_offset +1] = { {+0.5f, +0.5f, +0.5f}, {0, +1.0f, 0} };
     vertices[v_offset +2] = { {-0.5f, +0.5f, -0.5f}, {0, +1.0f, 0} };
     vertices[v_offset +3] = { {-0.5f, +0.5f, +0.5f}, {0, +1.0f, 0} };

     indices[i_offset + 0] = v_offset + 0;
     indices[i_offset + 1] = v_offset + 2;
     indices[i_offset + 2] = v_offset + 1;

     indices[i_offset + 3] = v_offset + 1;
     indices[i_offset + 4] = v_offset + 2;
     indices[i_offset + 5] = v_offset + 3;

     v_offset += 4; i_offset += 6;*/

     //vertex vertices[24] = {
     //    { {-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },
     //    {{0.5f, -0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },
     //    {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },
     //    {{0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },

     //    { {-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },
     //    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },
     //    {{0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },
     //    {{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },

     //    { {-0.5f, -0.5f, 0.5f}, {-1.0f, 0.0f, 0.0f} },  // 8
     //    { {-0.5f, 0.5f, 0.5f}, {-1.0f, 0.0f, 0.0f} },   // 9
     //    { {-0.5f, -0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f} }, // 10
     //    { {-0.5f, 0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f} },  // 11

     //// Right face
     //{ {0.5f, -0.5f, 0.5f}, {1.0f, 0.0f, 0.0f} },   // 12
     //{ {0.5f, 0.5f, 0.5f}, {1.0f, 0.0f, 0.0f} },    // 13
     //{ {0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f} },  // 14
     //{ {0.5f, 0.5f, -0.5f}, {1.0f, 0.0f, 0.0f} },   // 15

     //// Top face
     //{ {-0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f} },   // 16
     //{ {0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f} },    // 17
     //{ {-0.5f, 0.5f, -0.5f}, {0.0f, 1.0f, 0.0f} },  // 18
     //{ {0.5f, 0.5f, -0.5f}, {0.0f, 1.0f, 0.0f} },   // 19

     //// Bottom face
     //{ {-0.5f, -0.5f, 0.5f}, {0.0f, -1.0f, 0.0f} }, // 20
     //{ {0.5f, -0.5f, 0.5f}, {0.0f, -1.0f, 0.0f} },  // 21
     //{ {-0.5f, -0.5f, -0.5f}, {0.0f, -1.0f, 0.0f} },// 22
     //{ {0.5f, -0.5f, -0.5f}, {0.0f, -1.0f, 0.0f} }

     //};


     //uint32_t indices[36]{
     //    0,1,2,
     //    2,1,3,

     //    4, 5, 6,
     //    6, 5, 7,

     //    8,9,10,
     //    10, 9, 11, 

     //    12, 13, 14,
     //    14, 13, 15, 

     //    16, 17, 18,
     //    18, 17, 19, 

     //    20, 21, 22,
     //    22, 21, 23,
     //}; 

     //create_com_buffer(device, vertices, 24, indices, 36); 

    HRESULT hr{ S_OK }; 

    D3D11_INPUT_ELEMENT_DESC input_element_desc[]{
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
    }; 

    shader::create_vs_from_cso(device, "geometric_primitive_vs.cso", vertex_shader.GetAddressOf(),
        input_layout.GetAddressOf(), input_element_desc, ARRAYSIZE(input_element_desc));
    shader::create_ps_from_cso(device, "geometric_primiteive_ps.cso", pixel_shader.GetAddressOf());

    D3D11_BUFFER_DESC buffer_desc{}; 
    buffer_desc.ByteWidth = sizeof(constants); 
    buffer_desc.Usage = D3D11_USAGE_DEFAULT; 
    buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER; 
    hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.GetAddressOf()); 
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
}

void geometric_primitive::create_com_buffer(ID3D11Device* device, vertex* vertices, size_t vertex_count, uint32_t* indices, size_t index_count) {
    HRESULT hr{ S_OK };

    D3D11_BUFFER_DESC buffer_desc{};
    D3D11_SUBRESOURCE_DATA subresource_data{};
    buffer_desc.ByteWidth = static_cast<UINT>(sizeof(vertex) * vertex_count);
    buffer_desc.Usage = D3D11_USAGE_DEFAULT;
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buffer_desc.CPUAccessFlags = 0;
    buffer_desc.MiscFlags = 0;
    buffer_desc.StructureByteStride = 0;
    subresource_data.pSysMem = vertices;
    subresource_data.SysMemPitch = 0;
    subresource_data.SysMemSlicePitch = 0;
    hr = device->CreateBuffer(&buffer_desc, &subresource_data, vertex_buffer.ReleaseAndGetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    buffer_desc.ByteWidth = static_cast<UINT>(sizeof(uint32_t) * index_count);
    buffer_desc.Usage = D3D11_USAGE_DEFAULT;
    buffer_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    subresource_data.pSysMem = indices;
    hr = device->CreateBuffer(&buffer_desc, &subresource_data, index_buffer.ReleaseAndGetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
}

void geometric_primitive::render(ID3D11DeviceContext* immediate_context, const DirectX::XMFLOAT4X4& world, const DirectX::XMFLOAT4& material_color)
{
    uint32_t stride{ sizeof(vertex) };
    uint32_t offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);
    immediate_context->IASetIndexBuffer(index_buffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    immediate_context->IASetInputLayout(input_layout.Get());

    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);

    constants data{ world, material_color };
    immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0);
    immediate_context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());

    D3D11_BUFFER_DESC buffer_desc{};
    index_buffer->GetDesc(&buffer_desc);
    immediate_context->DrawIndexed(buffer_desc.ByteWidth / sizeof(uint32_t), 0, 0);


}

geometric_cube::geometric_cube(ID3D11Device* device) : geometric_primitive(device) {
    vertex vertices[24] = {};
    uint32_t indices[36] = {};

    uint32_t v_offset = 0;
    uint32_t i_offset = 0;

    //-z
    vertices[v_offset + 0] = { {-0.5f, +0.5f, -0.5f}, {0, 0, -1.0f} };
    vertices[v_offset + 1] = { {+0.5f, +0.5f, -0.5f}, {0, 0, -1.0f} };
    vertices[v_offset + 2] = { {-0.5f, -0.5f, -0.5f}, {0, 0, -1.0f} };
    vertices[v_offset + 3] = { {+0.5f, -0.5f, -0.5f}, {0, 0, -1.0f} };

    indices[i_offset + 0] = v_offset + 0;
    indices[i_offset + 1] = v_offset + 1;
    indices[i_offset + 2] = v_offset + 2;

    indices[i_offset + 3] = v_offset + 1;
    indices[i_offset + 4] = v_offset + 3;
    indices[i_offset + 5] = v_offset + 2;

    v_offset += 4; i_offset += 6;

    //z
    vertices[v_offset + 0] = { {-0.5f, +0.5f, +0.5f}, {0, 0, +1.0f} };
    vertices[v_offset + 1] = { {+0.5f, +0.5f, +0.5f}, {0, 0, +1.0f} };
    vertices[v_offset + 2] = { {-0.5f, -0.5f, +0.5f}, {0, 0, +1.0f} };
    vertices[v_offset + 3] = { {+0.5f, -0.5f, +0.5f}, {0, 0, +1.0f} };

    indices[i_offset + 0] = v_offset + 0;
    indices[i_offset + 1] = v_offset + 2;
    indices[i_offset + 2] = v_offset + 1;

    indices[i_offset + 3] = v_offset + 1;
    indices[i_offset + 4] = v_offset + 2;
    indices[i_offset + 5] = v_offset + 3;

    v_offset += 4; i_offset += 6;

    //-x
    vertices[v_offset + 0] = { {-0.5f, -0.5f, +0.5f}, {-1.0f, 0, 0} };
    vertices[v_offset + 1] = { {-0.5f, +0.5f, +0.5f}, {-1.0f, 0, 0} };
    vertices[v_offset + 2] = { {-0.5f, -0.5f, -0.5f}, {-1.0f, 0, 0} };
    vertices[v_offset + 3] = { {-0.5f, +0.5f, -0.5f}, {-1.0f, 0, 0} };

    indices[i_offset + 0] = v_offset + 0;
    indices[i_offset + 1] = v_offset + 1;
    indices[i_offset + 2] = v_offset + 2;

    indices[i_offset + 3] = v_offset + 1;
    indices[i_offset + 4] = v_offset + 3;
    indices[i_offset + 5] = v_offset + 2;

    v_offset += 4; i_offset += 6;

    //x
    vertices[v_offset + 0] = { {+0.5f, -0.5f, +0.5f}, {+1.0f, 0, 0} };
    vertices[v_offset + 1] = { {+0.5f, +0.5f, +0.5f}, {+1.0f, 0, 0} };
    vertices[v_offset + 2] = { {+0.5f, -0.5f, -0.5f}, {+1.0f, 0, 0} };
    vertices[v_offset + 3] = { {+0.5f, +0.5f, -0.5f}, {+1.0f, 0, 0} };

    indices[i_offset + 0] = v_offset + 0;
    indices[i_offset + 1] = v_offset + 2;
    indices[i_offset + 2] = v_offset + 1;

    indices[i_offset + 3] = v_offset + 1;
    indices[i_offset + 4] = v_offset + 2;
    indices[i_offset + 5] = v_offset + 3;

    v_offset += 4; i_offset += 6;

    //-y
    vertices[v_offset + 0] = { {+0.5f, -0.5f, -0.5f}, {0, -1.0f, 0} };
    vertices[v_offset + 1] = { {+0.5f, -0.5f, +0.5f}, {0, -1.0f, 0} };
    vertices[v_offset + 2] = { {-0.5f, -0.5f, -0.5f}, {0, -1.0f, 0} };
    vertices[v_offset + 3] = { {-0.5f, -0.5f, +0.5f}, {0, -1.0f, 0} };

    indices[i_offset + 0] = v_offset + 0;
    indices[i_offset + 1] = v_offset + 1;
    indices[i_offset + 2] = v_offset + 2;

    indices[i_offset + 3] = v_offset + 1;
    indices[i_offset + 4] = v_offset + 3;
    indices[i_offset + 5] = v_offset + 2;

    v_offset += 4; i_offset += 6;

    //y
    vertices[v_offset + 0] = { {+0.5f, +0.5f, -0.5f}, {0, +1.0f, 0} };
    vertices[v_offset + 1] = { {+0.5f, +0.5f, +0.5f}, {0, +1.0f, 0} };
    vertices[v_offset + 2] = { {-0.5f, +0.5f, -0.5f}, {0, +1.0f, 0} };
    vertices[v_offset + 3] = { {-0.5f, +0.5f, +0.5f}, {0, +1.0f, 0} };

    indices[i_offset + 0] = v_offset + 0;
    indices[i_offset + 1] = v_offset + 2;
    indices[i_offset + 2] = v_offset + 1;

    indices[i_offset + 3] = v_offset + 1;
    indices[i_offset + 4] = v_offset + 2;
    indices[i_offset + 5] = v_offset + 3;

    v_offset += 4; i_offset += 6;

    //vertex vertices[24] = {
    //    { {-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },
    //    {{0.5f, -0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },
    //    {{-0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },
    //    {{0.5f, 0.5f, 0.5f}, {0.0f, 0.0f, 1.0f} },

    //    { {-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },
    //    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },
    //    {{0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },
    //    {{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, -1.0f} },

    //    { {-0.5f, -0.5f, 0.5f}, {-1.0f, 0.0f, 0.0f} },  // 8
    //    { {-0.5f, 0.5f, 0.5f}, {-1.0f, 0.0f, 0.0f} },   // 9
    //    { {-0.5f, -0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f} }, // 10
    //    { {-0.5f, 0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f} },  // 11

    //// Right face
    //{ {0.5f, -0.5f, 0.5f}, {1.0f, 0.0f, 0.0f} },   // 12
    //{ {0.5f, 0.5f, 0.5f}, {1.0f, 0.0f, 0.0f} },    // 13
    //{ {0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f} },  // 14
    //{ {0.5f, 0.5f, -0.5f}, {1.0f, 0.0f, 0.0f} },   // 15

    //// Top face
    //{ {-0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f} },   // 16
    //{ {0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f} },    // 17
    //{ {-0.5f, 0.5f, -0.5f}, {0.0f, 1.0f, 0.0f} },  // 18
    //{ {0.5f, 0.5f, -0.5f}, {0.0f, 1.0f, 0.0f} },   // 19

    //// Bottom face
    //{ {-0.5f, -0.5f, 0.5f}, {0.0f, -1.0f, 0.0f} }, // 20
    //{ {0.5f, -0.5f, 0.5f}, {0.0f, -1.0f, 0.0f} },  // 21
    //{ {-0.5f, -0.5f, -0.5f}, {0.0f, -1.0f, 0.0f} },// 22
    //{ {0.5f, -0.5f, -0.5f}, {0.0f, -1.0f, 0.0f} }

    //};


    //uint32_t indices[36]{
    //    0,1,2,
    //    2,1,3,

    //    4, 5, 6,
    //    6, 5, 7,

    //    8,9,10,
    //    10, 9, 11, 

    //    12, 13, 14,
    //    14, 13, 15, 

    //    16, 17, 18,
    //    18, 17, 19, 

    //    20, 21, 22,
    //    22, 21, 23,
    //}; 

    create_com_buffer(device, vertices, 24, indices, 36);
}

geometric_cylinder::geometric_cylinder(ID3D11Device* device) : geometric_primitive(device) {
    const int slices = 20;  // Number of slices for the cylinder
    const float radius = 0.5f;
    const float height = 1.0f;

    std::vector<vertex> vertices;
    std::vector<uint32_t> indices;

 /*   vertex vertices[24] = {};
    uint32_t indices[36] = {};*/

    // Generate vertices for the top and bottom circles
    for (int i = 0; i <= slices; ++i) {
        float theta = (float)i / (float)slices * DirectX::XM_2PI;
        float x = radius * cosf(theta);
        float z = radius * sinf(theta);

        vertices.push_back({ { x, height / 2.0f, z }, { 0, 1, 0 } });  // Top circle
        vertices.push_back({ { x, -height / 2.0f, z }, { 0, -1, 0 } });  // Bottom circle
    }

    // Generate side vertices
    for (int i = 0; i <= slices; ++i) {
        float theta = (float)i / (float)slices * DirectX::XM_2PI;
        float x = radius * cosf(theta);
        float z = radius * sinf(theta);

        vertices.push_back({ { x, height / 2.0f, z }, { x, 0, z } });
        vertices.push_back({ { x, -height / 2.0f, z }, { x, 0, z } });
    }

    // Generate indices for the top and bottom circles
    for (int i = 0; i < slices; ++i) {
        indices.push_back(i * 2);
        indices.push_back((i * 2 + 2) % (slices * 2));
        indices.push_back(i * 2 + 1);

        indices.push_back(i * 2 + 1);
        indices.push_back((i * 2 + 2) % (slices * 2));
        indices.push_back((i * 2 + 3) % (slices * 2));
    }

    // Generate indices for the sides
    for (int i = 0; i < slices; ++i) {
        int startIndex = slices * 2 + i * 2;
        indices.push_back(startIndex);
        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 2);

        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 3);
        indices.push_back(startIndex + 2);
    }

    create_com_buffer(device, vertices.data(), vertices.size(), indices.data(), indices.size());
}

geometric_sphere::geometric_sphere(ID3D11Device* device) : geometric_primitive(device) {
    const int latitudeBands = 30;
    const int longitudeBands = 30;
    const float radius = 0.5f;

    std::vector<vertex> vertices;
    std::vector<uint32_t> indices;

    for (int latNumber = 0; latNumber <= latitudeBands; latNumber++) {
        float theta = latNumber * DirectX::XM_PI / latitudeBands;
        float sinTheta = sinf(theta);
        float cosTheta = cosf(theta);

        for (int longNumber = 0; longNumber <= longitudeBands; longNumber++) {
            float phi = longNumber * 2.0f * DirectX::XM_PI / longitudeBands;
            float sinPhi = sinf(phi);
            float cosPhi = cosf(phi);

            float x = cosPhi * sinTheta;
            float y = cosTheta;
            float z = sinPhi * sinTheta;
            float u = 1.0f - (float)longNumber / (float)longitudeBands;
            float v = 1.0f - (float)latNumber / (float)latitudeBands;

            vertices.push_back({ { radius * x, radius * y, radius * z }, { x, y, z } });
        }
    }

    for (int latNumber = 0; latNumber < latitudeBands; latNumber++) {
        for (int longNumber = 0; longNumber < longitudeBands; longNumber++) {
            int first = (latNumber * (longitudeBands + 1)) + longNumber;
            int second = first + longitudeBands + 1;

            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);

            indices.push_back(second);
            indices.push_back(second + 1);
            indices.push_back(first + 1);
        }
    }

    create_com_buffer(device, vertices.data(), vertices.size(), indices.data(), indices.size());
}

geometric_capsule::geometric_capsule(ID3D11Device* device) : geometric_primitive(device) {
    const int latitudeBands = 15;  // Fewer bands for the caps to simplify the mesh
    const int longitudeBands = 30;
    const float radius = 0.5f;
    const float cylinderHeight = 1.0f; // Height of the central cylinder

    std::vector<vertex> vertices;
    std::vector<uint32_t> indices;

    // Generate vertices for the top hemisphere
    for (int latNumber = 0; latNumber <= latitudeBands / 2; latNumber++) {
        float theta = latNumber * DirectX::XM_PI / latitudeBands;
        float sinTheta = sinf(theta);
        float cosTheta = cosf(theta);

        for (int longNumber = 0; longNumber <= longitudeBands; longNumber++) {
            float phi = longNumber * 2.0f * DirectX::XM_PI / longitudeBands;
            float sinPhi = sinf(phi);
            float cosPhi = cosf(phi);

            float x = cosPhi * sinTheta;
            float y = cosTheta;
            float z = sinPhi * sinTheta;

            vertices.push_back({ { radius * x, (radius * y) + (cylinderHeight / 2.0f), radius * z }, { x, y, z } });
        }
    }

    // Generate vertices for the bottom hemisphere
    for (int latNumber = latitudeBands / 2; latNumber <= latitudeBands; latNumber++) {
        float theta = latNumber * DirectX::XM_PI / latitudeBands;
        float sinTheta = sinf(theta);
        float cosTheta = cosf(theta);

        for (int longNumber = 0; longNumber <= longitudeBands; longNumber++) {
            float phi = longNumber * 2.0f * DirectX::XM_PI / longitudeBands;
            float sinPhi = sinf(phi);
            float cosPhi = cosf(phi);

            float x = cosPhi * sinTheta;
            float y = cosTheta;
            float z = sinPhi * sinTheta;

            vertices.push_back({ { radius * x, (radius * y) - (cylinderHeight / 2.0f), radius * z }, { x, y, z } });
        }
    }

    // Generate indices for the sphere caps and the connecting cylinder
    for (int latNumber = 0; latNumber < latitudeBands; latNumber++) {
        for (int longNumber = 0; longNumber < longitudeBands; longNumber++) {
            int first = (latNumber * (longitudeBands + 1)) + longNumber;
            int second = first + longitudeBands + 1;

            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);

            indices.push_back(second);
            indices.push_back(second + 1);
            indices.push_back(first + 1);
        }
    }

    create_com_buffer(device, vertices.data(), vertices.size(), indices.data(), indices.size());
}