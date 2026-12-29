#pragma once
#include <d3d9.h>
#include <d3dcommon.h>
#include <string>
#include "GameScene.h"

// Number given to a #define of the shader file (the built-in one without a file), 0 when it is not there
float shader_setting(const char* name);
const std::string& shader_source();             // the text of the shader file in use, empty before it is loaded
int shader_version();                           // changes each time it is loaded, 0 before
// Null when it does not compile (logged)
ID3DBlob* compile_shader(const std::string& source, const char* entry, const char* profile);

// The full screen effect: copies the back buffer, computes the bloom, draws the graded image back.
// All the device state it changes is restored.
class SceneEffect {
public:
    explicit SceneEffect(IDirect3DDevice9* device) : device(device) {}
    ~SceneEffect() { release_all(); }

    // `image`: the scene with its tones above white (FullRange), null when it is on the screen. False when nothing was drawn
    bool apply(IDirect3DTexture9* image, IDirect3DTexture9* effects = nullptr);
    bool is_enabled() const { return enabled && !targets_failed; }
    void before_reset();                          // video memory resources must be gone before a Reset
    // Replaces the depth buffer of the device by a texture of the same size: the depth buffers the game creates can't
    // be read by a shader. Called right after the device creation / reset, before the game asks for its depth buffer.
    void replace_depth_buffer();
    // Keeps the camera and the fog the game gives to its vertex shaders
    void on_vertex_constants(UINT start, const float* data, UINT count);
    // What the water needs to know how deep it is. No texture: the depth can't be read
    struct Depth { IDirect3DTexture9* texture; IDirect3DSurface9* surface; const float* projection; const float* forward; };
    Depth depth() const { return { has_camera ? depth_buffer.texture : nullptr, depth_buffer.surface, projection, camera.forward }; }
    void on_frame_end();                          // toggle key, shader file reload

private:
    struct Target { IDirect3DTexture9* texture = nullptr; IDirect3DSurface9* surface = nullptr; UINT width = 0, height = 0; };
    enum Pass { PASS_TONE, PASS_BRIGHT, PASS_DOWNSAMPLE, PASS_BLUR, PASS_OCCLUSION, PASS_SHAFTS, PASS_HALF_SIZE_BLUR, PASS_AVERAGE, PASS_SHAFT_CELLS, PASS_CLOUD_CELLS, PASS_COMPOSITE, PASS_SMOOTH, PASS_COUNT };

    bool create_targets(const D3DSURFACE_DESC& screen);
    bool create_target(Target& target, UINT width, UINT height, D3DFORMAT format);
    bool load_shaders();
    void set_states();
    void set_place(bool use_depth);
    void draw(Pass pass, const Target& destination, const Target& source, float direction_x = 0, float direction_y = 0);
    void release_targets();
    void release_shaders();
    void release_all();

    IDirect3DDevice9* device;
    IDirect3DStateBlock9* saved_state = nullptr;
    IDirect3DVertexShader9* vertex_shader = nullptr;
    IDirect3DPixelShader9* pixel_shaders[PASS_COUNT] = {};
    IDirect3DVertexDeclaration9* vertex_format = nullptr;
    Target scene, graded, near_bloom, near_temp, wide_bloom, wide_temp, occlusion, half_size, half_temp, average, shaft_cells, cloud_cells;
    Target depth_buffer;                          // not in the other ones: lives as long as the device settings
    float projection[4] = {}, center[2] = {};     // x scale, y scale, depth = [2] + [3] / distance; screen center
    float fog[8] = { 0, 1 };                      // visible part = [0] * distance + [1]; [4..6] color
    Camera camera = {};
    bool has_camera = false;
    D3DSURFACE_DESC screen_desc = {};
    FILETIME file_time = {};
    DWORD last_file_check = 0;
    bool enabled = true, key_was_down = false, shaders_tried = false, targets_failed = false, first_apply = true;
};
