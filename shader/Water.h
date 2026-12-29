#pragma once
#include <d3d9.h>
#include <map>

class SceneEffect;

// Replaces the water of the maps, battlefields and towns. The game draws it after the ground, as a transparent picture that
// moves (with small reflections on some maps). Here the shader of H5X_Shader.fx (WATER_SHADER) sees what is under the
// surface and how deep: color by depth, waves that bend what is seen through them, foam along the shores.
// Same for the lava: dark crust that drifts, broken by glowing cracks. The lake of the Fortress town is a model with a moving
// picture (M_CLOUDS_H5), without shadows.
// Needs the readable depth buffer (SceneEffect) and the floating point image of the scene (FullRange).
class Water {
public:
    Water(IDirect3DDevice9* device, const SceneEffect& effect) : device(device), effect(effect) {}
    ~Water();

    void begin_scene() { copied = false; }
    // Around a draw of the game into `scene`: true when it is water, drawn with our shader until end_draw
    bool begin_draw(IDirect3DSurface9* scene, UINT width, UINT height);
    void end_draw();
    void release_all();                         // before a Reset

private:
    enum Kind { NOT_WATER, PLAIN, REFLECTING, MOVING_PICTURE };
    enum Liquid { WATER, LAVA, BOG, LIQUID_COUNT, OTHER };
    Kind kind_of(IDirect3DVertexShader9* shader);
    Liquid liquid_drawn();
    bool lava_picture();
    void load();
    bool create_waves();

    static const DWORD SAMPLERS = 5;
    IDirect3DDevice9* device;
    const SceneEffect& effect;
    std::map<IDirect3DVertexShader9*, Kind> kinds;              // by shader of the game (referenced)
    IDirect3DVertexShader9* vertex_shader = nullptr;
    IDirect3DPixelShader9* pixel_shaders[LIQUID_COUNT] = {};
    IDirect3DTexture9* waves = nullptr;
    IDirect3DTexture9* below = nullptr;         // copy of the scene without the water
    IDirect3DSurface9* below_surface = nullptr;
    UINT width = 0, height = 0;
    int version = 0;                            // of the shader file
    bool copied = false, failed = false;

    // state of the game during a replaced draw
    bool marked = false;
    DWORD game_separate = FALSE, game_mark[4] = {};
    IDirect3DVertexShader9* game_vertex = nullptr;
    IDirect3DPixelShader9* game_pixel = nullptr;
    IDirect3DBaseTexture9* game_textures[SAMPLERS] = {};
    DWORD game_samplers[SAMPLERS][6] = {}, game_fog = 0, game_alpha_test = 0;
};
