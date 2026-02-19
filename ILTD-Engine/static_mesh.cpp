#include "static_mesh.h"
#include <vector>
#include "memory.h"
#include <WICTextureLoader.h>
#include "misc.h"
#include <fstream>
#include <sstream>
#include "shader.h"
#include "filesystem"


using namespace DirectX; 

static_mesh::static_mesh(ID3D11Device* device, const wchar_t* obj_filename) : reverse_v(reverse_v) {
    

    std::vector<vertex> vertices; 
    std::vector<uint32_t> indices; 
    uint32_t current_index{ 0 }; 

    std::vector<XMFLOAT3> positions; 
    std::vector<XMFLOAT3> normals; 
    std::vector<XMFLOAT2> texcoords; 
    std::vector<std::wstring> mtl_filenames; 

    HRESULT hr{ S_OK };

    D3D11_INPUT_ELEMENT_DESC input_element_desc[]{
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
          D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0
        },
    };

    shader::create_vs_from_cso(device, "static_mesh_vs.cso", vertex_shader.GetAddressOf(),
        input_layout.GetAddressOf(), input_element_desc, ARRAYSIZE(input_element_desc));
    shader::create_ps_from_cso(device, "static_mesh_ps.cso", pixel_shader.GetAddressOf());

    D3D11_BUFFER_DESC buffer_desc{};
    buffer_desc.ByteWidth = sizeof(constants);
    buffer_desc.Usage = D3D11_USAGE_DEFAULT;
    buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.GetAddressOf());
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    std::wifstream fin(obj_filename); 
    _ASSERT_EXPR(fin, L"OBJ file not found."); 
    wchar_t command[256]; 

    positions.reserve(1000000); // Example size, adjust based on expected input
    normals.reserve(1000000);
    texcoords.reserve(1000000); 
    while (fin) {
        fin >> command; 
        if (0 == wcscmp(command, L"v")) {
            float x, y, z; 
            fin >> x >> y >> z; 
            positions.push_back({ x , y, z }); 
            fin.ignore(1024, L'\n'); 
        }
        else if (0 == wcscmp(command, L"vn")) {
            float i, j, k; 
            fin >> i >> j >> k; 
            normals.push_back({ i, j, k }); 
            fin.ignore(1024, L'\n'); 
        }
        else if (0 == wcscmp(command, L"vt")) {
            float u, v; 
            fin >> u >> v; 
            if (reverse_v) {
                v = 1.0f - v; // Reverse the V coordinate if needed
            }
            texcoords.push_back({  u, 1.0f - v });
            fin.ignore(1024, L'\n'); 
        }
        else if (0 == wcscmp(command, L"f")) {
            for (size_t i = 0; i < 3; i++) {
                vertex vertex; 
                size_t v, vt, vn; 

                fin >> v; 
                vertex.position = positions.at(v - 1);
                if (L'/' == fin.peek()) {
                    fin.ignore(1); 
                    if (L'/' != fin.peek()) {
                        fin >> vt; 
                        vertex.texcoord = texcoords.at(vt - 1); 
                      

                    }
                    if (L'/' == fin.peek()) {
                        fin.ignore(1); 
                        fin >> vn; 
                        vertex.normal = normals.at(vn - 1);
                    }
                }
                vertices.push_back(vertex); 
                indices.push_back(current_index++); 
            }
            fin.ignore(1024, L'\n'); 
        }
        else if (0 == wcscmp(command, L"mtllib")) {
            wchar_t mtllib[256]; 
            fin >> mtllib; 
            mtl_filenames.push_back(mtllib); 
        }
        else if (0 == wcscmp(command, L"usemtl")) {
            wchar_t usemtl[MAX_PATH]{ 0 };
            fin >> usemtl;
            subsets.push_back({ usemtl, static_cast<uint32_t>(indices.size()), 0 });
        }
        else {
            fin.ignore(1024, L'\n'); 
        }
    }
    fin.close(); 

    //std::vector<subset>::reverse_iterator iterator = subsets.rbegin();
    //iterator->index_count = static_cast<uint32_t>(indices.size()) - iterator->index_start; 
    //for (iterator = subsets.rbegin() + 1; iterator != subsets.rend(); ++iterator) {
    //    iterator->index_count = (iterator - 1)->index_start - iterator->index_start; 
    //}

    //std::filesystem::path mtl_filename(obj_filename); 
    //mtl_filename.replace_filename(std::filesystem::path(mtl_filenames[0]).filename()); 
    //
    //fin.open(mtl_filename); 
    //_ASSERT_EXPR(fin, L"MTL file not found."); 

    //while (fin)
    //{
    //    fin >> command; 
    //    if (0 == wcscmp(command, L"map_Kd")) {
    //        fin.ignore(); 
    //        wchar_t map_Kd[256]; 
    //        fin >> map_Kd; 

    //        std::filesystem::path path(obj_filename); 
    //        path.replace_filename(std::filesystem::path(map_Kd).filename()); 
    //        //texture_filename = path; 
    //        materials.rbegin()->texture_filename[0] = path;
    //        fin.ignore(1024, L'\n'); 
    //    }
    //    else if (0 == wcscmp(command, L"map_bump") || 0 == wcscmp(command, L"bump")) {
    //        fin.ignore(); 
    //        wchar_t map_bump[256]; 
    //        fin >> map_bump; 
    //        std::filesystem::path path(obj_filename); 
    //        path.replace_filename(std::filesystem::path(map_bump).filename());
    //        materials.rbegin()->texture_filename[1] = path; 
    //        fin.ignore(1024, L'\n'); 
    //    }
    //    else if (0 == wcscmp(command, L"newmtl")) {
    //        fin.ignore(); 
    //        wchar_t newmtl[256]; 
    //        material material; 
    //        fin >> newmtl; 
    //        material.name = newmtl; 
    //        materials.push_back(material); 
    //    }
    //    else if (0 == wcscmp(command, L"Kd")) {
    //        float r, g, b; 
    //        fin >> r >> g >> b; 
    //        materials.rbegin()->Kd = { r, g, b, 1 }; 
    //        fin.ignore(1024, L'\n'); 
    //    }
    //    else {
    //        fin.ignore(1024, L'\n'); 
    //    }
    //    
    //}
    //fin.close(); 
    if (!subsets.empty()) {
        auto iterator = subsets.rbegin();
        iterator->index_count = static_cast<uint32_t>(indices.size()) - iterator->index_start;
        for (iterator = subsets.rbegin() + 1; iterator != subsets.rend(); ++iterator) {
            iterator->index_count = (iterator - 1)->index_start - iterator->index_start;
        }
    }

    std::filesystem::path mtl_filename(obj_filename);
    if (!mtl_filenames.empty()) {
        mtl_filename.replace_filename(std::filesystem::path(mtl_filenames[0]).filename());

        fin.open(mtl_filename);
        if (fin) {
            while (fin) {
                fin >> command;
                if (0 == wcscmp(command, L"map_Kd")) {
                    fin.ignore();
                    wchar_t map_Kd[256];
                    fin >> map_Kd;

                    std::filesystem::path path(obj_filename);
                    path.replace_filename(std::filesystem::path(map_Kd).filename());
                    materials.rbegin()->texture_filename[0] = path;
                    fin.ignore(1024, L'\n');
                }
                else if (0 == wcscmp(command, L"map_bump") || 0 == wcscmp(command, L"bump")) {
                    fin.ignore();
                    wchar_t map_bump[256];
                    fin >> map_bump;
                    std::filesystem::path path(obj_filename);
                    path.replace_filename(std::filesystem::path(map_bump).filename());
                    materials.rbegin()->texture_filename[1] = path;
                    fin.ignore(1024, L'\n');
                }
                else if (0 == wcscmp(command, L"newmtl")) {
                    fin.ignore();
                    wchar_t newmtl[256];
                    material material;
                    fin >> newmtl;
                    material.name = newmtl;
                    materials.push_back(material);
                }
                else if (0 == wcscmp(command, L"Kd")) {
                    float r, g, b;
                    fin >> r >> g >> b;
                    materials.rbegin()->Kd = { r, g, b, 1 };
                    fin.ignore(1024, L'\n');
                }
                else {
                    fin.ignore(1024, L'\n');
                }
            }
            fin.close();
        }
        else {
            // MTL file not found; create a default material
            materials.push_back({ L"DefaultMaterial" });
        }
    }
    else {
        // No MTL filenames were found; create a default material
        materials.push_back({ L"DefaultMaterial" });
    }

    // Ensure materials vector is not empty
    if (materials.empty()) {
        materials.push_back({ L"DefaultMaterial" });
    }
    D3D11_TEXTURE2D_DESC texture2d_desc{};
    //texture::load_texture_from_file(device,texture_filename.c_str(), shader_resource_view.GetAddressOf(),&texture2d_desc);
    for (material& material : materials) {
        wprintf(L"Rendering material: %s\n", material.name.c_str());
        if (!material.texture_filename[0].empty()) {
            hr = texture::load_texture_from_file(device, material.texture_filename[0].c_str(), material.shader_resourceview[0].GetAddressOf(), &texture2d_desc);
            if (FAILED(hr)) {
                make_dummy_texture(device, material.shader_resourceview[0].GetAddressOf(), 0x920C0CFF, 16); // Dummy color texture
            }
        }
        else {
            make_dummy_texture(device, material.shader_resourceview[0].GetAddressOf(), 0xFFFFFFFF, 16); // Dummy color texture
        }

        if (!material.texture_filename[1].empty()) {
            hr = texture::load_texture_from_file(device, material.texture_filename[1].c_str(), material.shader_resourceview[1].GetAddressOf(), &texture2d_desc);
            if (FAILED(hr)) {
                make_dummy_texture(device, material.shader_resourceview[1].GetAddressOf(), 0xFFFF7F7F, 16); // Dummy normal map
            }
        }
        else {
            make_dummy_texture(device, material.shader_resourceview[1].GetAddressOf(), 0xFFFF7F7F, 16); // Dummy normal map
        }
        
    }

  
    create_com_buffers(device, vertices.data(), vertices.size(), indices.data(), indices.size()); 
}

void static_mesh::create_com_buffers(ID3D11Device* device, vertex* vertices, size_t vertex_count, uint32_t* indices, size_t index_count) {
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

void static_mesh::render(ID3D11DeviceContext* immediate_context, const DirectX::XMFLOAT4X4& world, const DirectX::XMFLOAT4& material_color) {

    uint32_t stride{ sizeof(vertex) };
    uint32_t offset{ 0 };
    immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);
    immediate_context->IASetIndexBuffer(index_buffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    immediate_context->IASetInputLayout(input_layout.Get());

    immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
    immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);

    for (const material& material : materials) {
        immediate_context->PSSetShaderResources(0, 1, material.shader_resourceview[0].GetAddressOf());
        immediate_context->PSSetShaderResources(1, 1, material.shader_resourceview[1].GetAddressOf());
        constants data{ world, material_color };
        XMStoreFloat4(&data.material_color, XMLoadFloat4(&material_color) * XMLoadFloat4(&material.Kd)); 
        immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0);
        immediate_context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());

        for (const subset& subset : subsets) {
            if (material.name == subset.usemtl) {
                immediate_context->DrawIndexed(subset.index_count, subset.index_start, 0); 
            }
        }
    }

   

   

    /*D3D11_BUFFER_DESC buffer_desc{};
    index_buffer->GetDesc(&buffer_desc);
    immediate_context->DrawIndexed(buffer_desc.ByteWidth / sizeof(uint32_t), 0, 0);*/

}

HRESULT static_mesh::make_dummy_texture(ID3D11Device* device, ID3D11ShaderResourceView** shader_resource_view, DWORD value/*0xAABBGGRR*/, UINT dimension) {
    HRESULT hr{ S_OK }; 

    D3D11_TEXTURE2D_DESC texture2d_desc{}; 
    texture2d_desc.Width = dimension; 
    texture2d_desc.Height = dimension; 
    texture2d_desc.MipLevels = 1; 
    texture2d_desc.ArraySize = 1; 
    texture2d_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; 
    texture2d_desc.SampleDesc.Count = 1; 
    texture2d_desc.Usage = D3D11_USAGE_DEFAULT; 
    texture2d_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE; 

    size_t texels = dimension * dimension; 
    unique_ptr<DWORD[]> sysmem{ make_unique<DWORD[]>(texels) }; 
    for (size_t i = 0; i < texels; ++i) sysmem[i] = value; 
    D3D11_SUBRESOURCE_DATA subresource_data{}; 
    subresource_data.pSysMem = sysmem.get(); 
    subresource_data.SysMemPitch = sizeof(DWORD) * dimension; 

    ComPtr<ID3D11Texture2D> texture2d; 
    hr = device->CreateTexture2D(&texture2d_desc, &subresource_data, &texture2d); 
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr)); 

    D3D11_SHADER_RESOURCE_VIEW_DESC shader_resource_view_desc{}; 
    shader_resource_view_desc.Format = texture2d_desc.Format; 
    shader_resource_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; 
    shader_resource_view_desc.Texture2D.MipLevels = 1; 
    hr = device->CreateShaderResourceView(texture2d.Get(), &shader_resource_view_desc, shader_resource_view); 
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr)); 

    return hr; 
}