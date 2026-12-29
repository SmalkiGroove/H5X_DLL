#include <windows.h>
#include <math.h>
#include <string>
#include <vector>
#include "FullRange.h"
#include "SceneEffect.h"
#include "Log.h"

static const D3DSAMPLERSTATETYPE SAMPLER_STATES[] = { D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER, D3DSAMP_MIPFILTER, D3DSAMP_SRGBTEXTURE };
static const UINT FIRST_CONSTANT = 20;          // the shaders of the game stop at 7

template <class T> static void release(T*& object) {
    if (object) object->Release();
    object = nullptr;
}

// The vertex shaders of the water are the only ones to use these constants together: 31 and 32 move the texture, 41 the
// surface (plain water), 34 to 36 place the reflections. 25 moves the pictures of the models that have a moving one, and gives
// no shadow: without the 24, 26 and 27 of the shadows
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
    if (kind == NOT_WATER && used[25] && used[30] && !used[24] && !used[26] && !used[27]) kind = MOVING_PICTURE;
    if (kind != NOT_WATER) shader_log("water: %s", kind == PLAIN ? "plain" : kind == REFLECTING ? "reflecting" : "moving pictures");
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

// {6C1F7A52-0B4E-4D0B-9E57-3A1D5C8E2F10}
static const GUID LIQUID = { 0x6c1f7a52, 0x0b4e, 0x4d0b, { 0x9e, 0x57, 0x3a, 0x1d, 0x5c, 0x8e, 0x2f, 0x10 } };

// The game draws lava and bogs as plain water, with their own pictures: not compressed for the water, compressed (DXT3) for
// the two others, where the lava is the red one
Water::Liquid Water::liquid_drawn() {
    IDirect3DBaseTexture9* base = nullptr;
    device->GetTexture(0, &base);
    Liquid liquid = OTHER;
    DWORD size = sizeof liquid;
    if (base && base->GetType() == D3DRTYPE_TEXTURE && FAILED(base->GetPrivateData(LIQUID, &liquid, &size))) {
        IDirect3DTexture9* picture = (IDirect3DTexture9*)base;
        const DWORD level = picture->GetLevelCount() - 1;       // the smallest
        D3DSURFACE_DESC desc = {};
        D3DLOCKED_RECT data;
        picture->GetLevelDesc(level, &desc);
        liquid = OTHER;
        if (desc.Format == D3DFMT_A8R8G8B8) liquid = WATER;
        else if (desc.Format == D3DFMT_DXT3 && desc.Pool != D3DPOOL_DEFAULT && SUCCEEDED(picture->LockRect(level, &data, nullptr, D3DLOCK_READONLY))) {
            int red = 0, green = 0;
            for (UINT y = 0; y < (desc.Height + 3) / 4; y++)
                for (UINT x = 0; x < (desc.Width + 3) / 4; x++) {
                    const WORD* colors = (const WORD*)((const BYTE*)data.pBits + y * data.Pitch + x * 16 + 8);
                    for (int i = 0; i < 2; i++) red += (colors[i] >> 11) * 2, green += colors[i] >> 5 & 63;
                }
            picture->UnlockRect(level);
            liquid = red > green * 2 ? LAVA : BOG;
        }
        base->SetPrivateData(LIQUID, &liquid, sizeof liquid, 0);
    }
    release(base);
    return liquid;
}

// A model whose texture is "lava" in materials.txt
bool Water::lava_picture() {
    IDirect3DBaseTexture9* base = nullptr;
    device->GetTexture(0, &base);
    const bool lava = base && base->GetType() == D3DRTYPE_TEXTURE && is_lava((IDirect3DTexture9*)base);
    release(base);
    return lava;
}

void Water::load() {
    if (version == shader_version()) return;
    version = shader_version();
    release(vertex_shader);
    for (auto& shader : pixel_shaders) release(shader);
    const std::string source = std::string("#define WATER_SHADER\n#define SHADOW_ON ") + (shader_setting("SHADOW_SOFT") > 0 ? "1\n" : "0\n") + shader_source();
    if (ID3DBlob* code = compile_shader(source, "WaterVS", "vs_2_0")) {
        device->CreateVertexShader((const DWORD*)code->GetBufferPointer(), &vertex_shader);
        code->Release();
    }
    const bool possible = vertex_shader && create_waves();
    static const struct { const char *setting, *shader, *name; } LIQUIDS[LIQUID_COUNT] = { { "WATER", "WaterPS", "water" }, { "LAVA", "LavaPS", "lava" }, { "BOG", "BogPS", "bog" } };
    for (int i = 0; i < LIQUID_COUNT; i++) {
        if (possible && shader_setting(LIQUIDS[i].setting) > 0)
            if (ID3DBlob* code = compile_shader(source, LIQUIDS[i].shader, "ps_2_a")) {
                device->CreatePixelShader((const DWORD*)code->GetBufferPointer(), &pixel_shaders[i]);
                code->Release();
            }
        shader_log("%s: %s", LIQUIDS[i].name, pixel_shaders[i] ? "ready" : "drawn as in the game");
    }
}

static const D3DRENDERSTATETYPE MARK_STATES[4] = { D3DRS_BLENDOPALPHA, D3DRS_SRCBLENDALPHA, D3DRS_DESTBLENDALPHA, D3DRS_COLORWRITEENABLE };

bool Water::begin_draw(IDirect3DSurface9* scene, UINT scene_width, UINT scene_height) {
    if (failed || shader_source().empty()) return false;
    device->GetVertexShader(&game_vertex);
    const Kind kind = game_vertex ? kind_of(game_vertex) : NOT_WATER;
    const SceneEffect::Depth depth = effect.depth();
    bool ours = kind != NOT_WATER && depth.texture && (kind != MOVING_PICTURE || (shader_setting("LAVA_IN_TOWN") > 0 && lava_picture()));
    Liquid liquid = OTHER;
    if (ours) {
        load();
        liquid = kind == REFLECTING ? WATER : kind == MOVING_PICTURE ? LAVA : liquid_drawn();
        ours = liquid != OTHER && pixel_shaders[liquid];
    }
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
    if (ours && liquid == WATER && !copied) {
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
    if (!ours || (liquid == WATER && !copied)) {
        release(game_vertex);
        return false;
    }

    device->GetPixelShader(&game_pixel);
    IDirect3DBaseTexture9* textures[SAMPLERS] = { waves, nullptr, liquid == WATER ? below : nullptr, depth.texture, nullptr };
    for (DWORD i = 0; i < SAMPLERS; i++) {
        device->GetTexture(i, &game_textures[i]);
        for (int state = 0; state < ARRAYSIZE(SAMPLER_STATES); state++) device->GetSamplerState(i, SAMPLER_STATES[state], &game_samplers[i][state]);
    }
    textures[1] = game_textures[1];             // the shadows
    if (kind == REFLECTING) textures[4] = game_textures[2];
    if (liquid == BOG) textures[4] = game_textures[0];
    for (DWORD i = 0; i < SAMPLERS; i++) {
        if (i == 1) continue;
        const bool repeated = i == 0 || i == 4 && liquid == BOG;
        const DWORD address = repeated ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP, filter = i == 3 ? D3DTEXF_POINT : D3DTEXF_LINEAR;
        const DWORD states[] = { address, address, filter, filter, (DWORD)(repeated ? D3DTEXF_LINEAR : D3DTEXF_NONE), FALSE };
        device->SetTexture(i, textures[i]);
        for (int state = 0; state < ARRAYSIZE(SAMPLER_STATES); state++) device->SetSamplerState(i, SAMPLER_STATES[state], states[state]);
    }

    const GameScene& place = shown_game_scene();
    DWORD onto = D3DBLEND_INVSRCALPHA;
    device->GetRenderState(D3DRS_DESTBLEND, &onto);
    float constants[6][4] = {
        { depth.projection[2], depth.projection[3], (GetTickCount() % 3600000) / 1000.0f, kind == REFLECTING && game_textures[2] ? 1.0f : 0.0f },
        { 1.0f / scene_width, 1.0f / scene_height, place.is_town ? 1.0f : 0.0f, kind != MOVING_PICTURE ? 0.0f : onto == D3DBLEND_ONE ? 2.0f : 1.0f },
        {}, {}, {},
        { depth.forward[0], depth.forward[1], depth.forward[2], 0 },
    };
    device->GetVertexShaderConstantF(9, constants[2], 1);       // the camera
    device->GetVertexShaderConstantF(20, constants[3], 1);      // color of the fog
    for (int i = 0; i < 3; i++) constants[4][i] = place.has_sun ? -place.sunlight[i] : i == 2 ? 1.0f : 0.0f;
    device->SetPixelShaderConstantF(FIRST_CONSTANT, constants[0], ARRAYSIZE(constants));
    set_shadow_scale(device);

    device->GetRenderState(D3DRS_FOGENABLE, &game_fog);
    device->GetRenderState(D3DRS_ALPHATESTENABLE, &game_alpha_test);
    device->SetRenderState(D3DRS_FOGENABLE, FALSE);             // in our shader: what is under the water has it already
    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    // The water does not write the depth: what reads it later sees the bottom. A negative alpha in the scene tells where it is
    device->GetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, &game_separate);
    marked = liquid != LAVA && onto == D3DBLEND_INVSRCALPHA && !game_separate;
    if (marked) {
        for (int i = 0; i < ARRAYSIZE(MARK_STATES); i++) device->GetRenderState(MARK_STATES[i], &game_mark[i]);
        const DWORD values[] = { D3DBLENDOP_REVSUBTRACT, D3DBLEND_ONE, D3DBLEND_ZERO, 0xF };
        for (int i = 0; i < ARRAYSIZE(MARK_STATES); i++) device->SetRenderState(MARK_STATES[i], values[i]);
        device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
    }
    device->SetVertexShader(vertex_shader);
    device->SetPixelShader(pixel_shaders[liquid]);
    return true;
}

void Water::end_draw() {
    if (marked) {
        device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
        for (int i = 0; i < ARRAYSIZE(MARK_STATES); i++) device->SetRenderState(MARK_STATES[i], game_mark[i]);
    }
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
    for (auto& shader : pixel_shaders) release(shader);
    for (auto& shader : kinds) shader.first->Release();
}
