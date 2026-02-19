#pragma once
#include <directxmath.h>
#include <wrl.h>
#include <d3d11.h>

class geometric_primitive {
public: 
	struct vertex
	{
		DirectX::XMFLOAT3 position; 
		DirectX::XMFLOAT3 normal; 
	};

	struct  constants
	{
		DirectX::XMFLOAT4X4 world; 
		DirectX::XMFLOAT4 material_color; 
	};

	float cameraEyeX = 0.0f, cameraEyeY = -10.0f, cameraEyeZ = 1.0f; 
	float cameraFocusX, cameraFocusY, cameraFocusZ = 0.0f; 
	float cameraUpX, cameraUpY = 1.0f, cameraUpZ; 

	DirectX::XMFLOAT3 scale = { 1.0f, 1.0f, 1.0f };
	DirectX::XMFLOAT3 rotation = { 0.0f, 0.0f, 0.0f };
	DirectX::XMFLOAT3 translation = { 0.0f, 0.0f, 0.0f };

private: 
	Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_buffer; 
	Microsoft::WRL::ComPtr<ID3D11Buffer> index_buffer; 

	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader; 
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader; 
	Microsoft::WRL::ComPtr<ID3D11InputLayout> input_layout; 
	Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffer; 

public:
	geometric_primitive(ID3D11Device* device); 
	virtual ~geometric_primitive() = default; 

	void render(ID3D11DeviceContext* immediate_context,
		const DirectX::XMFLOAT4X4& world, const DirectX::XMFLOAT4& material_color); 

protected: 
	void create_com_buffer(ID3D11Device* device, vertex* vertices, size_t vertex_count, uint32_t* indices, size_t index_count); 
};

class geometric_cube : public geometric_primitive {
public:
	geometric_cube(ID3D11Device* device);
	~geometric_cube() override {};
};

class geometric_cylinder : public geometric_primitive {
public:
	geometric_cylinder(ID3D11Device* device);
	~geometric_cylinder() override {};
};

class geometric_sphere : public geometric_primitive {
public:
	geometric_sphere(ID3D11Device* device);
	~geometric_sphere() override {};
};

class geometric_capsule : public geometric_primitive {
public:
	geometric_capsule(ID3D11Device* device);
	~geometric_capsule() override {};
};