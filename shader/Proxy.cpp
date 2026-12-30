#include <windows.h>
#include <d3d9.h>
#include <stdarg.h>
#include <stdio.h>
#include <share.h>
#include <stdlib.h>
#include <string.h>
#include "d3d9_forwards.h"
#include "SceneEffect.h"
#include "FullRange.h"
#include "GameHooks.h"
#include "EngineSettings.h"
#include "Log.h"

// d3d9.dll placed in the game's bin folder: the game loads it instead of the system one. It passes everything to the
// system d3d9.dll, except:
//   - the scene effect (SceneEffect.cpp), run between the 3D scene and the interface (GameHooks.cpp)
//   - the image the 3D scene is drawn into, which keeps the tones above white (FullRange.cpp)
//   - the depth buffer, replaced by one the effect can read (SceneEffect::replace_depth_buffer)
//   - the texture filter and shadow map size of the game (EngineSettings.cpp)
//   - the available texture memory, capped at 1 GB: the game reads it as a signed number, and lowers its texture
//     quality when a large amount looks negative (same fix as the d3d9.dll this one replaces)

static HMODULE this_module;
static bool in_game;                    // the hooks are in place: this is H5X.exe
static SceneEffect* current_effect;     // of the game's only device
static FullRange* current_range;

// ---------------------------------------------------------------- log

void path_next_to_dll(const char* file_name, char* path, unsigned path_size) {
    GetModuleFileNameA(this_module, path, path_size);
    char* name = strrchr(path, '\\');
    name = name ? name + 1 : path;
    strcpy_s(name, path_size - (name - path), file_name);
}

void shader_log(const char* format, ...) {
    static FILE* file = [] {
        char path[MAX_PATH];
        path_next_to_dll("H5X_Shader.log", path, MAX_PATH);
        return _fsopen(path, "w", _SH_DENYWR);
    }();
    if (!file) return;
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fputc('\n', file);
    fflush(file);
}

// ---------------------------------------------------------------- device

class Device : public IDirect3DDevice9 {
public:
    Device(IDirect3DDevice9* real, IDirect3D9* parent) : real(real), parent(parent), effect(new SceneEffect(real)), range(new FullRange(real, *effect)) {
        parent->AddRef();
        current_effect = effect;
        current_range = range;
        if (use_depth()) effect->replace_depth_buffer();
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (riid != IID_IUnknown && riid != IID_IDirect3DDevice9) return E_NOINTERFACE;
        *object = this;
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references; }
    ULONG STDMETHODCALLTYPE Release() override {
        if (--references) return references;
        delete this;
        return 0;
    }
    HRESULT STDMETHODCALLTYPE GetDirect3D(IDirect3D9** direct3d) override {
        if (!direct3d) return D3DERR_INVALIDCALL;
        parent->AddRef();
        *direct3d = parent;
        return D3D_OK;
    }
    UINT STDMETHODCALLTYPE GetAvailableTextureMem() override { return min(real->GetAvailableTextureMem(), 0x40000000u); }
    HRESULT STDMETHODCALLTYPE Reset(D3DPRESENT_PARAMETERS* parameters) override {
        range->release_all();
        effect->before_reset();
        HRESULT result = real->Reset(parameters);
        if (SUCCEEDED(result) && use_depth()) effect->replace_depth_buffer();
        return result;
    }
    HRESULT STDMETHODCALLTYPE Present(const RECT* source, const RECT* destination, HWND window, const RGNDATA* dirty) override {
        if (in_game) {
            if (range->end()) range->copy_to_screen();          // a scene without interface after it
            game_frame_end();
            effect->on_frame_end();
        }
        return real->Present(source, destination, window, dirty);
    }
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantF(UINT start, const float* data, UINT count) override {
        effect->on_vertex_constants(start, data, count);
        return real->SetVertexShaderConstantF(start, data, count);
    }
    HRESULT STDMETHODCALLTYPE CreatePixelShader(const DWORD* code, IDirect3DPixelShader9** shader) override {
        HRESULT result = real->CreatePixelShader(code, shader);
        if (in_game && SUCCEEDED(result) && shader && *shader) range->on_create_shader(code, *shader);
        return result;
    }
    HRESULT STDMETHODCALLTYPE SetPixelShader(IDirect3DPixelShader9* shader) override { return range->set_shader(shader); }
    HRESULT STDMETHODCALLTYPE DrawIndexedPrimitive(D3DPRIMITIVETYPE type, INT base, UINT first_vertex, UINT vertices,
                                                   UINT first_index, UINT count) override {
        const bool replaced = range->begin_draw();
        HRESULT result = real->DrawIndexedPrimitive(type, base, first_vertex, vertices, first_index, count);
        if (range->begin_letters()) {
            real->DrawIndexedPrimitive(type, base, first_vertex, vertices, first_index, count);
            range->end_letters();
        }
        if (replaced) range->end_draw();
        return result;
    }
    HRESULT STDMETHODCALLTYPE SetRenderTarget(DWORD index, IDirect3DSurface9* target) override {
        return real->SetRenderTarget(index, range->real_target(target));
    }
    HRESULT STDMETHODCALLTYPE GetRenderTarget(DWORD index, IDirect3DSurface9** target) override {
        HRESULT result = real->GetRenderTarget(index, target);
        if (FAILED(result) || !target || !*target) return result;
        IDirect3DSurface9* seen = range->game_target(*target);
        if (seen != *target) {
            seen->AddRef();
            (*target)->Release();
            *target = seen;
        }
        return result;
    }
    HRESULT STDMETHODCALLTYPE StretchRect(IDirect3DSurface9* source, const RECT* source_rect, IDirect3DSurface9* destination,
                                          const RECT* destination_rect, D3DTEXTUREFILTERTYPE filter) override {
        return real->StretchRect(range->real_target(source), source_rect, range->real_target(destination), destination_rect, filter);
    }
    HRESULT STDMETHODCALLTYPE GetRenderTargetData(IDirect3DSurface9* target, IDirect3DSurface9* destination) override {
        if (range->real_target(target) != target) range->copy_to_screen();     // the format of the screen is expected
        return real->GetRenderTargetData(target, destination);
    }
    IDirect3DDevice9_FORWARDS

private:
    // the test program (test/test_shader.cpp) sets the variable
    static bool use_depth() {
        char place[8];
        if (in_game) return true;
        if (!GetEnvironmentVariableA("H5X_SHADER_TEST", place, sizeof place)) return false;
        set_test_place(atoi(place) % PLACE_COUNT);
        return true;
    }

    ~Device() {
        if (current_effect == effect) current_effect = nullptr;
        if (current_range == range) current_range = nullptr;
        delete range;
        delete effect;                      // its resources hold the device: free them first
        real->Release();
        parent->Release();
    }

    ULONG references = 1;
    IDirect3DDevice9* real;
    IDirect3D9* parent;
    SceneEffect* effect;
    FullRange* range;
};

class Direct3D : public IDirect3D9 {
public:
    explicit Direct3D(IDirect3D9* real) : real(real) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (riid != IID_IUnknown && riid != IID_IDirect3D9) return E_NOINTERFACE;
        *object = this;
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references; }
    ULONG STDMETHODCALLTYPE Release() override {
        if (--references) return references;
        real->Release();
        delete this;
        return 0;
    }
    HRESULT STDMETHODCALLTYPE CreateDevice(UINT adapter, D3DDEVTYPE type, HWND window, DWORD flags,
                                           D3DPRESENT_PARAMETERS* parameters, IDirect3DDevice9** device) override {
        // The game asks for a "pure" device, whose state can't be read: the effect needs to save and restore it
        if (in_game) flags &= ~D3DCREATE_PUREDEVICE;
        HRESULT result = real->CreateDevice(adapter, type, window, flags, parameters, device);
        if (in_game) shader_log("device created: 0x%08X", result);
        if (SUCCEEDED(result) && device && *device) *device = new Device(*device, this);
        return result;
    }
    IDirect3D9_FORWARDS

private:
    ULONG references = 1;
    IDirect3D9* real;
};

// ---------------------------------------------------------------- exports

static void begin_scene() {
    if (current_range && current_effect->is_enabled()) current_range->begin();
}

static void apply_effect() {
    if (!current_effect) return;
    IDirect3DTexture9* image = current_range->end();
    if (!current_effect->apply(image, current_range->effects()) && image) current_range->copy_to_screen();
}

// For the test program: runs the effect on the current device's back buffer
extern "C" void __cdecl H5XShader_Apply() { apply_effect(); }
extern "C" void __cdecl H5XShader_Begin() { begin_scene(); }

extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT version) {
    static auto create = [] {
        char path[MAX_PATH];
        UINT length = GetSystemDirectoryA(path, MAX_PATH);
        strcpy_s(path + length, MAX_PATH - length, "\\d3d9.dll");
        HMODULE system = LoadLibraryA(path);
        return system ? (IDirect3D9 * (WINAPI*)(UINT)) GetProcAddress(system, "Direct3DCreate9") : nullptr;
    }();
    IDirect3D9* real = create ? create(version) : nullptr;
    return real ? new Direct3D(real) : nullptr;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        this_module = module;
        DisableThreadLibraryCalls(module);
        in_game = install_game_hooks(begin_scene, apply_effect);     // before the game's code starts
        if (in_game) install_engine_settings();
    }
    return TRUE;
}
