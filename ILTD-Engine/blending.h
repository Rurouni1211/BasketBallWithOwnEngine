//#pragma once
//#include <d3d11.h>
//#include <directxmath.h>
//#include <vector>
//#include <wrl.h>
//#include "framework.h"
//
//class OK {
//public:
//	enum BLEND_STATE {
//		NONE = 0,
//		ALPHA,
//		ADD,
//		SUB,
//		MULTIPLY,
//		REPLACE,
//		LIGHTEN,
//		DARKEN,
//		SCREEN,
//
//		BLEND_STATE_MAX
//	};
//
//	static BLEND_STATE blend_no;
//
//	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_stencil_states[BLEND_STATE_MAX] = {};
//
//	Microsoft::WRL::ComPtr<ID3D11BlendState> blend_states[BLEND_STATE_MAX];
//
//	OK(ID3D11Device* device);
//	~OK() {}; 
//	void blendingFormula(); 
//
//	//blending with dropdown 
//	 const char* items[BLEND_STATE_MAX] = { "Option 1", "Option 2", "Option 3", "Option 4", "Option 5", "Option 6", "Option 7", "Option 8", "Option 9"};
//	 BLEND_STATE current_blend = NONE;
//};