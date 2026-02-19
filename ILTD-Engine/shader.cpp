#include "shader.h"
#include "misc.h"

#include <windows.h>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>
#include <memory>

using namespace std;

// -----------------------------------------------
// Helper: Get EXE directory (where EngineTestAgain.exe is)
// -----------------------------------------------
static std::filesystem::path GetExeDir()
{
    wchar_t buffer[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    std::filesystem::path exePath(buffer);
    return exePath.parent_path();
}

// -----------------------------------------------
// Helper: Convert const char* -> wstring (simple ASCII)
// If your filenames are ASCII (sprite_vs.cso, etc.) this is fine.
// -----------------------------------------------
static std::wstring ToWide(const char* s)
{
    if (!s) return L"";
    int len = (int)strlen(s);
    std::wstring ws;
    ws.resize(len);
    for (int i = 0; i < len; ++i) ws[i] = (wchar_t)(unsigned char)s[i];
    return ws;
}

// -----------------------------------------------
// Helper: Try opening a file by searching common locations
// Returns opened FILE* and also writes the resolved path to outResolvedPath
// -----------------------------------------------
static FILE* OpenCsoFileSmart(const char* cso_name, std::filesystem::path& outResolvedPath)
{
    if (!cso_name || cso_name[0] == '\0')
        return nullptr;

    std::filesystem::path requested(cso_name);

    // If caller passed an absolute path, try it directly first.
    std::vector<std::filesystem::path> candidates;

    if (requested.is_absolute())
    {
        candidates.push_back(requested);
    }
    else
    {
        // 1) Current working directory
        candidates.push_back(std::filesystem::current_path() / requested);

        // 2) EXE directory
        candidates.push_back(GetExeDir() / requested);

        // 3) Common subfolders (keep these consistent in your project)
        candidates.push_back(std::filesystem::current_path() / L"shaders" / requested);
        candidates.push_back(GetExeDir() / L"shaders" / requested);

        candidates.push_back(std::filesystem::current_path() / L"resources" / requested);
        candidates.push_back(GetExeDir() / L"resources" / requested);
    }

    for (const auto& p : candidates)
    {
        if (std::filesystem::exists(p))
        {
            FILE* fp = nullptr;
            // _wfopen_s needs wide path
            std::wstring w = p.wstring();
            _wfopen_s(&fp, w.c_str(), L"rb");
            if (fp)
            {
                outResolvedPath = p;
                return fp;
            }
        }
    }

    // Not found
    outResolvedPath.clear();
    return nullptr;
}

// -----------------------------------------------
// shader::create_vs_from_cso
// -----------------------------------------------
HRESULT shader::create_vs_from_cso(
    ID3D11Device* device,
    const char* cso_name,
    ID3D11VertexShader** vertex_shader,
    ID3D11InputLayout** input_layout,
    D3D11_INPUT_ELEMENT_DESC* input_element_desc,
    UINT num_elements)
{
    _ASSERT_EXPR(device, "device is null");
    _ASSERT_EXPR(vertex_shader, "vertex_shader out ptr is null");

    std::filesystem::path resolved;
    FILE* fp = OpenCsoFileSmart(cso_name, resolved);

    if (!fp)
    {
        std::wstringstream ws;
        ws << L"[shader] VS CSO File not found\n\n";
        ws << L"Requested: " << ToWide(cso_name) << L"\n";
        ws << L"WorkingDir: " << std::filesystem::current_path().wstring() << L"\n";
        ws << L"ExeDir: " << GetExeDir().wstring() << L"\n\n";
        ws << L"Fix: Put the .cso next to the exe OR in (exe)\\shaders\\\n";
        MessageBoxW(nullptr, ws.str().c_str(), L"CSO missing", MB_OK);
        OutputDebugStringW(ws.str().c_str());

        _ASSERT_EXPR_A(false, "CSO File not found");
        return E_FAIL;
    }

    // Read file
    fseek(fp, 0, SEEK_END);
    long cso_sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    std::unique_ptr<unsigned char[]> cso_data = std::make_unique<unsigned char[]>(cso_sz);
    fread(cso_data.get(), cso_sz, 1, fp);
    fclose(fp);

    // Create VS
    HRESULT hr = device->CreateVertexShader(cso_data.get(), cso_sz, nullptr, vertex_shader);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // Create input layout if requested
    if (input_layout)
    {
        hr = device->CreateInputLayout(input_element_desc, num_elements, cso_data.get(), cso_sz, input_layout);
        _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
    }

    // Debug prints
    {
        std::wstringstream ws;
        ws << L"[shader] Loaded VS CSO: " << resolved.wstring() << L"\n";
        OutputDebugStringW(ws.str().c_str());
    }

    return hr;
}

// -----------------------------------------------
// shader::create_ps_from_cso
// -----------------------------------------------
HRESULT shader::create_ps_from_cso(
    ID3D11Device* device,
    const char* cso_name,
    ID3D11PixelShader** pixel_shader)
{
    _ASSERT_EXPR(device, "device is null");
    _ASSERT_EXPR(pixel_shader, "pixel_shader out ptr is null");

    std::filesystem::path resolved;
    FILE* fp = OpenCsoFileSmart(cso_name, resolved);

    if (!fp)
    {
        std::wstringstream ws;
        ws << L"[shader] PS CSO File not found\n\n";
        ws << L"Requested: " << ToWide(cso_name) << L"\n";
        ws << L"WorkingDir: " << std::filesystem::current_path().wstring() << L"\n";
        ws << L"ExeDir: " << GetExeDir().wstring() << L"\n\n";
        ws << L"Fix: Put the .cso next to the exe OR in (exe)\\shaders\\\n";
        MessageBoxW(nullptr, ws.str().c_str(), L"CSO missing", MB_OK);
        OutputDebugStringW(ws.str().c_str());

        _ASSERT_EXPR_A(false, "CSO File not found shader");
        return E_FAIL;
    }

    // Read file
    fseek(fp, 0, SEEK_END);
    long cso_sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    std::unique_ptr<unsigned char[]> cso_data = std::make_unique<unsigned char[]>(cso_sz);
    fread(cso_data.get(), cso_sz, 1, fp);
    fclose(fp);

    // Create PS
    HRESULT hr = device->CreatePixelShader(cso_data.get(), cso_sz, nullptr, pixel_shader);
    _ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

    // Debug prints
    {
        std::wstringstream ws;
        ws << L"[shader] Loaded PS CSO: " << resolved.wstring() << L"\n";
        OutputDebugStringW(ws.str().c_str());
    }

    return hr;
}
