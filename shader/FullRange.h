#pragma once
#include <d3d9.h>
#include <map>
#include <string>
#include "Water.h"

void set_shadow_scale(IDirect3DDevice9* device);        // pixel shader constant of `soft_shadow`, before a draw
bool is_lava(IDirect3DTexture9* texture);               // by H5X_Materials.txt

// Lets the 3D scene keep what is brighter than white. The pixel shaders of the game multiply the light by 4 (mul_x4_sat),
// then cut the result at white, and the screen can't hold more: white feathers, snow or cloth lose their drawing.
// During the scene:
//   - these shaders are replaced by a translation without the cut
//   - the game draws into a floating point image instead of the screen
// The scene effect then brings the image back to the range of the screen. The interface is drawn as before.
//
// The terrain of the maps and battlefields also gets its relief and finer detail here: its draws use the same translation,
// where the texture is read by the `ground` function of H5X_Shader.fx. The models (creatures, buildings, trees) get relief
// and highlights the same way, from its `model` function.
//
// Fire, smoke and spells fade where they cut into something, and their light is also drawn in an image of its own: the scene
// effect lowers it apart, and lights what is around with it (`effect_light` of H5X_Shader.fx).
//
// The cast shadows get a soft edge in all these shaders (`soft_shadow` of H5X_Shader.fx).
class FullRange {
public:
    FullRange(IDirect3DDevice9* device, const SceneEffect& effect) : device(device), effect(effect), water(device, effect) {}
    ~FullRange();

    void begin();                               // before the scene
    // After the scene: the screen is the render target again. Returns the image of the scene, null when it is already on
    // the screen. The caller has to draw it there, or call copy_to_screen
    IDirect3DTexture9* end();
    void copy_to_screen();
    IDirect3DTexture9* effects() const { return effects_drawn ? light : nullptr; }     // light of the fire and spells of the last scene
    void release_all();                         // video memory resources must be gone before a Reset

    // What the game sees and sets
    IDirect3DSurface9* real_target(IDirect3DSurface9* target) const { return active && target == screen ? surface : target; }
    IDirect3DSurface9* game_target(IDirect3DSurface9* target) const { return active && target == surface ? screen : target; }
    void on_create_shader(const DWORD* code, IDirect3DPixelShader9* shader);
    HRESULT set_shader(IDirect3DPixelShader9* shader);
    // Around a draw of the game: true when it is the terrain, a model or water, drawn with its own shader until end_draw
    bool begin_draw();
    void end_draw();
    bool begin_letters();                       // between the two: true when the draw has to be made again, for the letters of a text
    void end_letters();

private:
    struct Uncut {
        IDirect3DPixelShader9* shader = nullptr;                // without the cut
        IDirect3DPixelShader9* ground = nullptr;                // the same for the terrain, compiled at its first use
        IDirect3DPixelShader9* model = nullptr;                 // the same for the models
        IDirect3DPixelShader9* soft = nullptr;                  // the same for what else receives shadows
        IDirect3DPixelShader9* light = nullptr;                 // the same for the effects that add their light
        IDirect3DPixelShader9* veil = nullptr;                  // the same for the transparent models: beams, spheres
        std::string source;                                     // of the first one
        bool particles = false;                                 // the one of the particles, which has nothing cut: no `shader`
        int version = 0;                                        // of the shader file `ground` and `model` were compiled with
        bool ground_tried = false, model_tried = false, soft_tried = false, light_tried = false, veil_tried = false;
    };

    bool create();
    static void release_uncut(Uncut& uncut);
    struct Positioned {
        IDirect3DVertexShader9* shader = nullptr;
        bool has_normal = false;
    };
    const Positioned& with_position(IDirect3DVertexShader9* shader);
    bool begin_own_draw();
    bool keep_mark();
    bool begin_text();
    bool begin_ground();
    bool create_noise();
    bool begin_model();
    bool begin_soft_shadow();
    bool begin_effect();
    bool create_light();
    bool replace_vertex_shader(bool needs_normal);
    void set_shadow_reading();
    void darken_fog();
    bool fog_darkened = false;
    DWORD game_fog_color = 0;                                   // of the game during a replaced draw
    DWORD game_shadow_filter = D3DTEXF_LINEAR;                  // of the game during a replaced draw
    void bind(IDirect3DSurface9* from, IDirect3DSurface9* to);

    IDirect3DDevice9* device;
    const SceneEffect& effect;
    Water water;
    bool water_drawn = false;                   // the draw replaced is water
    std::map<IDirect3DPixelShader9*, Uncut> uncut_shaders;      // by shader of the game
    // of the game (referenced) -> also giving the position on the map, null when it can't
    std::map<IDirect3DVertexShader9*, Positioned> position_shaders;
    IDirect3DVertexShader9* game_vertex = nullptr;              // the one of the game during a replaced draw
    Uncut* current = nullptr;                   // of the shader set, null without
    IDirect3DTexture9* texture = nullptr;
    IDirect3DSurface9* surface = nullptr;       // of the texture
    IDirect3DTexture9* light = nullptr;         // of the effects
    IDirect3DSurface9* light_surface = nullptr;
    IDirect3DTexture9* noise = nullptr;         // random values, for the ground
    DWORD game_color_write = 0;                 // of the game during a draw that must not write the alpha, else 0
    DWORD game_letters[7] = {};                 // states of the game during the second draw of a text
    D3DVIEWPORT9 game_viewport = {};
    bool text_drawn = false;                    // its rectangle must not write the depth
    bool ground_drawn = false;                  // the draw replaced is the ground
    bool effects_drawn = false, light_failed = false, effect_drawn = false;      // in this scene, never possible, the draw replaced
    IDirect3DBaseTexture9* game_texture = nullptr;              // of the game during a replaced draw, on DEPTH_SAMPLER
    DWORD game_sampler[5] = {}, game_alpha_test = 0;
    IDirect3DSurface9* screen = nullptr;        // the back buffer, not referenced: only valid when active
    IDirect3DPixelShader9* game_shader = nullptr;   // the one the game set, referenced
    UINT width = 0, height = 0;
    bool active = false, failed = false;
};
