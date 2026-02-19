#include "BlendingN.h"

const char* BlendingN::items[] = {
    "None", "Alpha", "Add", "Subtract", "Multiply", "Lighten", "Darken", "Screen"
};

BlendingN::BLEND_STATE BlendingN::current_blend = BlendingN::NONE;

BlendingN::BlendingN() {}

BlendingN::BlendingN(ID3D11Device* device)
{
    if (!device) return;

    HRESULT hr;

    // „Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ Blend States „Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ

    D3D11_BLEND_DESC desc{};
    desc.AlphaToCoverageEnable = FALSE;
    desc.IndependentBlendEnable = FALSE;
    desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    // 0: NONE (no blending = opaque)
    desc.RenderTarget[0].BlendEnable = FALSE;
    hr = device->CreateBlendState(&desc, &blend_states[NONE]);

    // 1: ALPHA (standard sprite transparency)
    desc.RenderTarget[0].BlendEnable = TRUE;
    desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    hr = device->CreateBlendState(&desc, &blend_states[ALPHA]);

    // 2: ADD
    desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    hr = device->CreateBlendState(&desc, &blend_states[ADD]);

    // 3: SUB
    desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
    hr = device->CreateBlendState(&desc, &blend_states[SUB]);

    // 4: MULTIPLY
    desc.RenderTarget[0].SrcBlend = D3D11_BLEND_DEST_COLOR;
    desc.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
    desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_DEST_ALPHA;
    desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    hr = device->CreateBlendState(&desc, &blend_states[MULTIPLY]);

    // 5: LIGHTEN
    desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_MAX;
    desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    hr = device->CreateBlendState(&desc, &blend_states[LIGHTEN]);

    // 6: DARKEN
    desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_MIN;
    hr = device->CreateBlendState(&desc, &blend_states[DARKEN]);

    // 7: SCREEN
    desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_COLOR;
    desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    hr = device->CreateBlendState(&desc, &blend_states[SCREEN]);

    // „Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ Depth Stencil States „Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ„Ÿ

    D3D11_DEPTH_STENCIL_DESC dsDesc{};
    dsDesc.DepthEnable = TRUE;
    dsDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

    // 0: Normal (write depth)
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    device->CreateDepthStencilState(&dsDesc, &depth_stencil_states[0]);

    // 1: No write (for transparent sprites)
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    device->CreateDepthStencilState(&dsDesc, &depth_stencil_states[1]);
}

BlendingN::~BlendingN() = default;

void BlendingN::SetBlendState(ID3D11DeviceContext* ctx, BLEND_STATE state)
{
    if (ctx && state < BLEND_STATE_MAX && blend_states[state])
    {
        current_blend = state;
        ctx->OMSetBlendState(blend_states[state].Get(), nullptr, 0xFFFFFFFF);
    }
}

void BlendingN::SetTransparentDepth(ID3D11DeviceContext* ctx)
{
    if (ctx && depth_stencil_states[1])
        ctx->OMSetDepthStencilState(depth_stencil_states[1].Get(), 0);
}

void BlendingN::SetNormalDepth(ID3D11DeviceContext* ctx)
{
    if (ctx && depth_stencil_states[0])
        ctx->OMSetDepthStencilState(depth_stencil_states[0].Get(), 0);
}