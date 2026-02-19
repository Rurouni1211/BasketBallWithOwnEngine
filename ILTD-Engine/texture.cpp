#include "texture.h"
#include <wrl.h>
#include <memory>
#include <functional>
#include "filesystem"
#include "DDSTextureLoader.h"
using namespace ::Microsoft::WRL;

map < wstring, ComPtr<ID3D11ShaderResourceView>> texture::resources;
//HRESULT texture::load_texture_from_file(ID3D11Device* device, const wchar_t* filename, ID3D11ShaderResourceView** shader_resource_view, D3D11_TEXTURE2D_DESC* texture2d_desc) {
//    HRESULT hr{ S_OK };
//    ComPtr<ID3D11Resource> resource;
//
//    auto it = resources.find(filename);
//    if (it != resources.end()) {
//        *shader_resource_view = it->second.Get();
//        (*shader_resource_view)->AddRef();
//        (*shader_resource_view)->GetResource(resource.GetAddressOf());
//    }
//    else {
//        hr = CreateWICTextureFromFile(device, filename, resource.GetAddressOf(), shader_resource_view);
//        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
//        resources.insert(make_pair(filename, *shader_resource_view));
//    }
//
//    ComPtr<ID3D11Texture2D> texture2d; 
//    hr = resource.Get()->QueryInterface<ID3D11Texture2D>(texture2d.GetAddressOf()); 
//    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr)); 
//    texture2d->GetDesc(texture2d_desc);
//
//    return hr; 
//}

HRESULT texture::load_texture_from_file(ID3D11Device* device, const wchar_t* filename, ID3D11ShaderResourceView** shader_resource_view, D3D11_TEXTURE2D_DESC* texture2d_desc) {
    HRESULT hr{ S_OK };
    ComPtr<ID3D11Resource> resource;
    std::filesystem::path dds_filename(filename); 
    dds_filename.replace_extension("dds"); 
    if (std::filesystem::exists(dds_filename.c_str())) {
        hr = CreateDDSTextureFromFile(device, dds_filename.c_str(), resource.GetAddressOf(), shader_resource_view); 
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr)); 
    }
    else {
        hr = CreateWICTextureFromFile(device, filename, resource.GetAddressOf(), shader_resource_view);
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
    }
    resources.insert(make_pair(filename, *shader_resource_view)); 

    return hr; 
}

void texture::release_all_textures() {
    resources.clear();
}