//#include "blending.h"
//
// Blending::Blending(ID3D11Device* device) {
//
//	Blending::blend_no = Blending::BLEND_STATE::NONE;
//	HRESULT hr{ S_OK };
//	D3D11_BLEND_DESC blend_desc{};
//	blend_desc.AlphaToCoverageEnable = FALSE;
//	blend_desc.IndependentBlendEnable = FALSE;
//	blend_desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
//
//	//Alpha
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::ALPHA]);
//
//	//NONE
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::NONE]);
//
//	//ADD
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::ADD]);
//
//	////SUBTRACT
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::SUB]);
//
//	////MULTIPLY
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_DEST_COLOR;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_DEST_ALPHA;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::MULTIPLY]);
//
//	////LIGHTEN
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_MAX;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_MIN;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::LIGHTEN]);
//
//	//DARKEN
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_MIN;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_MAX;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::DARKEN]);
//
//	//SCREEN
//	blend_desc.RenderTarget[0].BlendEnable = TRUE;
//	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
//	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_COLOR;
//	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
//	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
//	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
//	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_MIN;
//	hr = device->CreateBlendState(&blend_desc, &blend_states[BLEND_STATE::SCREEN]);
//}