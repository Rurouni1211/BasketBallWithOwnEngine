#pragma once

#include <d3d11.h>
#include <wrl.h>

class BlendingN
{
public:
    enum BLEND_STATE
    {
        NONE = 0,       // no blending (opaque)
        ALPHA,          // standard alpha blending (what you want for sprites)
        ADD,
        SUB,
        MULTIPLY,
        LIGHTEN,
        DARKEN,
        SCREEN,
        BLEND_STATE_MAX
    };

    static const char* items[BLEND_STATE_MAX];
    static BLEND_STATE current_blend;

    Microsoft::WRL::ComPtr<ID3D11BlendState> blend_states[BLEND_STATE_MAX];

    // Depth states: 0 = normal (write), 1 = no write (for transparent)
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_stencil_states[2];

    BlendingN();
    BlendingN(ID3D11Device* device);
    ~BlendingN();

    void SetBlendState(ID3D11DeviceContext* ctx, BLEND_STATE state);
    void SetTransparentDepth(ID3D11DeviceContext* ctx); // call before drawing transparent sprites
    void SetNormalDepth(ID3D11DeviceContext* ctx);      // restore after
};

extern BlendingN blending;  // global if you want, or make it a member of framework