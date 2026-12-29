#pragma once
#include <d3d9.h>
#include <map>

// Lets the 3D scene keep what is brighter than white. The pixel shaders of the game multiply the light by 4 (mul_x4_sat),
// then cut the result at white, and the screen can't hold more: white feathers, snow or cloth lose their drawing.
// During the scene:
//   - these shaders are replaced by a translation without the cut
//   - the game draws into a floating point image instead of the screen
// The scene effect then brings the image back to the range of the screen. The interface is drawn as before.
class FullRange {
public:
    explicit FullRange(IDirect3DDevice9* device) : device(device) {}
    ~FullRange();

    void begin();                               // before the scene
    // After the scene: the screen is the render target again. Returns the image of the scene, null when it is already on
    // the screen. The caller has to draw it there, or call copy_to_screen
    IDirect3DTexture9* end();
    void copy_to_screen();
    void release_all();                         // video memory resources must be gone before a Reset

    // What the game sees and sets
    IDirect3DSurface9* real_target(IDirect3DSurface9* target) const { return active && target == screen ? surface : target; }
    IDirect3DSurface9* game_target(IDirect3DSurface9* target) const { return active && target == surface ? screen : target; }
    void on_create_shader(const DWORD* code, IDirect3DPixelShader9* shader);
    HRESULT set_shader(IDirect3DPixelShader9* shader);

private:
    bool create();
    void bind(IDirect3DSurface9* from, IDirect3DSurface9* to);

    IDirect3DDevice9* device;
    std::map<IDirect3DPixelShader9*, IDirect3DPixelShader9*> uncut_shaders;     // of the game -> without the cut
    IDirect3DTexture9* texture = nullptr;
    IDirect3DSurface9* surface = nullptr;       // of the texture
    IDirect3DSurface9* screen = nullptr;        // the back buffer, not referenced: only valid when active
    IDirect3DPixelShader9* game_shader = nullptr;   // the one the game set, referenced
    UINT width = 0, height = 0;
    bool active = false, failed = false;
};
