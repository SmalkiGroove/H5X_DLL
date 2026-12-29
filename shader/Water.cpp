#include <windows.h>
#include <math.h>
#include <string>
#include <vector>
#include "Water.h"
#include "SceneEffect.h"
#include "Log.h"

static const D3DSAMPLERSTATETYPE SAMPLER_STATES[] = { D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER, D3DSAMP_MIPFILTER, D3DSAMP_SRGBTEXTURE };
static const UINT FIRST_CONSTANT = 20;          // the shaders of the game stop at 7

template <class T> static void release(T*& object) {
    if (object) object->Release();
    object = nullptr;
}

// The vertex shaders of the water are the only ones to use these constants together: 31 and 32 move the texture, 41 the
// surface (plain water), 34 to 36 place the reflections
Water::Kind Water::kind_of(IDirect3DVertexShader9* shader) {
    auto known = kinds.find(shader);
    if (known != kinds.end()) return known->second;
    shader->AddRef();                           // its address can't become the one of another shader
    Kind& kind = kinds[shader];
    kind = NOT_WATER;
    UINT size = 0;
    shader->GetFunction(nullptr, &size);
    std::vector<DWORD> code(size / sizeof(DWORD));
    if (code.size() < 2 || FAILED(shader->GetFunction(code.data(), &size)) || code[0] != D3DVS_VERSION(1, 1)) return kind;
    bool used[96] = {};
    for (size_t i = 1; i < code.size() && code[i] != D3DSIO_END; i++) {
        if (!(code[i] & 0x80000000)) {
            const DWORD opcode = code[i] & D3DSI_OPCODE_MASK;
            if (opcode == D3DSIO_COMMENT) i += (code[i] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
            else if (opcode == D3DSIO_DCL) i += 2;
            else if (opcode == D3DSIO_DEF) i += 5;
        } else if ((code[i] & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT == D3DSPR_CONST && (code[i] & D3DSP_REGNUM_MASK) < 96)
            used[code[i] & D3DSP_REGNUM_MASK] = true;
    }
    if (used[31] && used[32] && used[41]) kind = PLAIN;
    if (used[31] && used[32] && used[34] && used[35] && used[36]) kind = REFLECTING;
    if (kind != NOT_WATER) shader_log("water: %s", kind == PLAIN ? "plain" : "reflecting");
    return kind;
}

// Waves repeating without a seam. Red, green: slope. Blue: height. Alpha: distance to the nearest of random points, whose
// lines look like light on the bottom, or foam
bool Water::create_waves() {
    if (waves) return true;
    static const int SIZE = 256, CELLS = 9, COUNT = 44;
    if (FAILED(device->CreateTexture(SIZE, SIZE, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &waves, nullptr))) return false;
    unsigned seed = 7;
    auto random = [&seed] { seed = seed * 1103515245u + 12345u; return ((seed >> 16) & 0x7FFF) / 32768.0f; };
    struct Wave { int x, y; float phase, size; } list[COUNT];
    for (Wave& wave : list) {
        float length;
        do {
            wave.x = (int)(random() * 33) - 16;
            wave.y = (int)(random() * 33) - 16;
            length = hypotf((float)wave.x, (float)wave.y);
        } while (length < 2 || length > 16);
        wave.phase = random() * 6.2831853f;
        wave.size = powf(length, -1.35f);
    }
    float points[CELLS][CELLS][2];
    for (auto& row : points) for (auto& point : row) point[0] = random(), point[1] = random();

    std::vector<float> values(SIZE * SIZE * 4);
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            float slope_x = 0, slope_y = 0, height = 0;
            for (const Wave& wave : list) {
                const float angle = (wave.x * x + wave.y * y) * 6.2831853f / SIZE + wave.phase, side = cosf(angle) * wave.size;
                height += sinf(angle) * wave.size;
                slope_x += side * wave.x;
                slope_y += side * wave.y;
            }
            const float at_x = (float)x * CELLS / SIZE, at_y = (float)y * CELLS / SIZE;
            float nearest = 9, second = 9;
            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++) {
                    const int cell_x = (int)at_x + i, cell_y = (int)at_y + j;
                    const float* point = points[(cell_y + CELLS) % CELLS][(cell_x + CELLS) % CELLS];
                    const float away = hypotf(cell_x + point[0] - at_x, cell_y + point[1] - at_y);
                    if (away < nearest) second = nearest, nearest = away;
                    else if (away < second) second = away;
                }
            float* value = &values[(y * SIZE + x) * 4];
            value[0] = 0.5f + slope_x * 0.09f;
            value[1] = 0.5f + slope_y * 0.09f;
            value[2] = 0.5f + height * 0.22f;
            value[3] = second - nearest;        // 0 on the lines between two points
        }
    int size = SIZE;
    for (DWORD level = 0; level < waves->GetLevelCount(); level++) {
        D3DLOCKED_RECT data;
        if (FAILED(waves->LockRect(level, &data, nullptr, 0))) return false;
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++) {
                const float* value = &values[(y * size + x) * 4];
                auto byte = [](float v) { return (DWORD)(min(max(v, 0.0f), 1.0f) * 255.0f + 0.5f); };
                ((DWORD*)((BYTE*)data.pBits + y * data.Pitch))[x] = byte(value[3]) << 24 | byte(value[0]) << 16 | byte(value[1]) << 8 | byte(value[2]);
            }
        waves->UnlockRect(level);
        size /= 2;
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++)
                for (int i = 0; i < 4; i++) {
                    const float* from = &values[(y * 2 * size * 2 + x * 2) * 4 + i];
                    values[(y * size + x) * 4 + i] = (from[0] + from[4] + from[size * 8] + from[size * 8 + 4]) / 4;
                }
    }
    return true;
}

// The game draws lava and bogs as plain water, with their own compressed pictures. The one of the water is not compressed
static bool is_water_picture(IDirect3DDevice9* device) {
    IDirect3DBaseTexture9* picture = nullptr;
    device->GetTexture(0, &picture);
    D3DSURFACE_DESC desc = {};
    if (picture && picture->GetType() == D3DRTYPE_TEXTURE) ((IDirect3DTexture9*)picture)->GetLevelDesc(0, &desc);
    release(picture);
    return desc.Format == D3DFMT_A8R8G8B8;
}

bool Water::load() {
    if (version == shader_version()) return pixel_shader && vertex_shader;
    version = shader_version();
    release(vertex_shader);
    release(pixel_shader);
    if (shader_setting("WATER") <= 0) return false;
    const std::string source = "#define WATER_SHADER\n" + shader_source();
    if (ID3DBlob* code = compile_shader(source, "WaterVS", "vs_2_0")) {
        device->CreateVertexShader((const DWORD*)code->GetBufferPointer(), &vertex_shader);
        code->Release();
    }
    if (ID3DBlob* code = compile_shader(source, "WaterPS", "ps_2_a")) {
        device->CreatePixelShader((const DWORD*)code->GetBufferPointer(), &pixel_shader);
        code->Release();
    }
    const bool ready = vertex_shader && pixel_shader && create_waves();
    shader_log("water: %s", ready ? "ready" : "drawn as in the game");
    if (!ready) release(pixel_shader);
    return ready;
}

bool Water::begin_draw(IDirect3DSurface9* scene, UINT scene_width, UINT scene_height) {
    if (failed || shader_source().empty()) return false;
    device->GetVertexShader(&game_vertex);
    const Kind kind = game_vertex ? kind_of(game_vertex) : NOT_WATER;
    const SceneEffect::Depth depth = effect.depth();
    bool ours = kind != NOT_WATER && depth.texture && (kind == REFLECTING || is_water_picture(device)) && load();
    if (ours) {                                 // not in the image of the reflections, and with the depth buffer we can read
        IDirect3DSurface9 *target = nullptr, *used = nullptr;
        DWORD writes = TRUE;
        device->GetRenderTarget(0, &target);
        device->GetDepthStencilSurface(&used);
        device->GetRenderState(D3DRS_ZWRITEENABLE, &writes);
        ours = target == scene && used == depth.surface && !writes;
        release(target);
        release(used);
    }
    if (ours && !copied) {
        if (!below || width != scene_width || height != scene_height) {
            release(below_surface);
            release(below);
            width = scene_width;
            height = scene_height;
            if (FAILED(device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &below, nullptr))
                || FAILED(below->GetSurfaceLevel(0, &below_surface))) failed = true;
        }
        copied = !failed && SUCCEEDED(device->StretchRect(scene, nullptr, below_surface, nullptr, D3DTEXF_NONE));
        if (!copied) {
            failed = true;
            shader_log("water: could not copy the scene");
        }
    }
    if (!ours || !copied) {
        release(game_vertex);
        return false;
    }

    device->GetPixelShader(&game_pixel);
    IDirect3DBaseTexture9* textures[SAMPLERS] = { waves, nullptr, below, depth.texture, nullptr };
    for (DWORD i = 0; i < SAMPLERS; i++) {
        device->GetTexture(i, &game_textures[i]);
        for (int state = 0; state < ARRAYSIZE(SAMPLER_STATES); state++) device->GetSamplerState(i, SAMPLER_STATES[state], &game_samplers[i][state]);
    }
    textures[1] = game_textures[1];             // the shadows
    if (kind == REFLECTING) textures[4] = game_textures[2];
    for (DWORD i = 0; i < SAMPLERS; i++) {
        if (i == 1) continue;
        const DWORD address = i == 0 ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP, filter = i == 3 ? D3DTEXF_POINT : D3DTEXF_LINEAR;
        const DWORD states[] = { address, address, filter, filter, (DWORD)(i == 0 ? D3DTEXF_LINEAR : D3DTEXF_NONE), FALSE };
        device->SetTexture(i, textures[i]);
        for (int state = 0; state < ARRAYSIZE(SAMPLER_STATES); state++) device->SetSamplerState(i, SAMPLER_STATES[state], states[state]);
    }

    const GameScene& place = shown_game_scene();
    float constants[6][4] = {
        { depth.projection[2], depth.projection[3], (GetTickCount() % 3600000) / 1000.0f, kind == REFLECTING && game_textures[2] ? 1.0f : 0.0f },
        { 1.0f / width, 1.0f / height, place.is_town ? 1.0f : 0.0f, 0 },
        {}, {}, {},
        { depth.forward[0], depth.forward[1], depth.forward[2], 0 },
    };
    device->GetVertexShaderConstantF(9, constants[2], 1);       // the camera
    device->GetVertexShaderConstantF(20, constants[3], 1);      // color of the fog
    for (int i = 0; i < 3; i++) constants[4][i] = place.has_sun ? -place.sunlight[i] : i == 2 ? 1.0f : 0.0f;
    device->SetPixelShaderConstantF(FIRST_CONSTANT, constants[0], ARRAYSIZE(constants));

    device->GetRenderState(D3DRS_FOGENABLE, &game_fog);
    device->GetRenderState(D3DRS_ALPHATESTENABLE, &game_alpha_test);
    device->SetRenderState(D3DRS_FOGENABLE, FALSE);             // in our shader: what is under the water has it already
    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    device->SetVertexShader(vertex_shader);
    device->SetPixelShader(pixel_shader);
    return true;
}

void Water::end_draw() {
    device->SetRenderState(D3DRS_FOGENABLE, game_fog);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, game_alpha_test);
    device->SetVertexShader(game_vertex);
    device->SetPixelShader(game_pixel);
    release(game_vertex);
    release(game_pixel);
    for (DWORD i = 0; i < SAMPLERS; i++) {
        device->SetTexture(i, game_textures[i]);
        release(game_textures[i]);
        for (int state = 0; state < ARRAYSIZE(SAMPLER_STATES); state++) device->SetSamplerState(i, SAMPLER_STATES[state], game_samplers[i][state]);
    }
}

void Water::release_all() {
    release(below_surface);
    release(below);
    copied = failed = false;
}

Water::~Water() {
    release_all();
    release(waves);
    release(vertex_shader);
    release(pixel_shader);
    for (auto& shader : kinds) shader.first->Release();
}
