#pragma once
#include <d3d9.h>
#include <map>
#include <string>

// Lets the 3D scene keep what is brighter than white. The pixel shaders of the game multiply the light by 4 (mul_x4_sat),
// then cut the result at white, and the screen can't hold more: white feathers, snow or cloth lose their drawing.
// During the scene:
//   - these shaders are replaced by a translation without the cut
//   - the game draws into a floating point image instead of the screen
// The scene effect then brings the image back to the range of the screen. The interface is drawn as before.
//
// The terrain of the maps and battlefields also gets its relief and finer detail here: its draws use the same translation,
// where the texture is read by the `ground` function of H5X_Shader.fx.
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
    // Around a draw of the game: true when it is the terrain, drawn with its own shader until end_ground
    bool begin_ground();
    void end_ground();

private:
    struct Uncut {
        IDirect3DPixelShader9* shader = nullptr;                // without the cut
        IDirect3DPixelShader9* ground = nullptr;                // the same for the terrain, compiled at its first use
        std::string source;                                     // of the first one
        int version = 0;                                        // of the shader file `ground` was compiled with
    };

    bool create();
    static void release_uncut(Uncut& uncut);
    IDirect3DVertexShader9* with_position(IDirect3DVertexShader9* shader);
    void bind(IDirect3DSurface9* from, IDirect3DSurface9* to);

    IDirect3DDevice9* device;
    std::map<IDirect3DPixelShader9*, Uncut> uncut_shaders;      // by shader of the game
    // of the game (referenced) -> also giving the position on the map, null when it can't
    std::map<IDirect3DVertexShader9*, IDirect3DVertexShader9*> position_shaders;
    IDirect3DVertexShader9* ground_vertex = nullptr;            // the one of the game during a draw of the terrain
    Uncut* current = nullptr;                   // of the shader set, null without
    IDirect3DTexture9* texture = nullptr;
    IDirect3DSurface9* surface = nullptr;       // of the texture
    IDirect3DSurface9* screen = nullptr;        // the back buffer, not referenced: only valid when active
    IDirect3DPixelShader9* game_shader = nullptr;   // the one the game set, referenced
    UINT width = 0, height = 0;
    bool active = false, failed = false;
};
