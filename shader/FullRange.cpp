#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <map>
#include <string>
#include <vector>
#include "FullRange.h"
#include "SceneEffect.h"
#include "Log.h"

static const D3DFORMAT FORMAT = D3DFMT_A16B16G16R16F;

template <class T> static void release(T*& object) {
    if (object) object->Release();
    object = nullptr;
}

// ---------------------------------------------------------------- shaders

// Direct3D 9 cuts what the shaders 1.x return at white, whatever they draw into: those of the game are translated to HLSL and
// compiled as 2.0, without the cut of their colors. Transparencies keep it. Returns an empty string for a shader that has
// nothing to gain, or uses something else than what the game's do: it is then left alone.

static std::string register_name(DWORD token) {
    DWORD type = ((token & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT) | ((token & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2);
    const char* names[] = { "r", "v", "c", "t" };               // D3DSPR_TEMP, INPUT, CONST, TEXTURE
    return type < 4 ? names[type] + std::to_string(token & D3DSP_REGNUM_MASK) : "";
}

static std::string source_value(DWORD token) {
    std::string name = register_name(token);
    if (name.empty()) return "";
    std::string swizzle = ".";
    for (int i = 0; i < 4; i++) swizzle += "xyzw"[(token >> (D3DSP_SWIZZLE_SHIFT + i * 2)) & 3];
    std::string value = name + swizzle;
    switch (token & D3DSP_SRCMOD_MASK) {
        case D3DSPSM_NONE:    return value;
        case D3DSPSM_NEG:     return "(-" + value + ")";
        case D3DSPSM_BIAS:    return "(" + value + " - 0.5)";
        case D3DSPSM_BIASNEG: return "(0.5 - " + value + ")";
        case D3DSPSM_SIGN:    return "(2.0 * " + value + " - 1.0)";
        case D3DSPSM_SIGNNEG: return "(1.0 - 2.0 * " + value + ")";
        case D3DSPSM_COMP:    return "(1.0 - " + value + ")";
        case D3DSPSM_X2:      return "(2.0 * " + value + ")";
        case D3DSPSM_X2NEG:   return "(-2.0 * " + value + ")";
    }
    return "";
}

std::string translate_shader(const DWORD* code, bool keep_cut) {
    if ((code[0] & 0xFFFFFF00) != 0xFFFF0100) return "";
    const bool version_1_4 = (code[0] & 0xFF) == 4;
    std::string constants, body, pending;
    bool cut_removed = false;
    char text[128];
    int count = 0;
    for (const DWORD* at = code + 1; *at != D3DSIO_END; ) {
        const DWORD instruction = *at++, opcode = instruction & D3DSI_OPCODE_MASK;
        if (opcode == D3DSIO_COMMENT) {
            at += (instruction & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
            continue;
        }
        if (opcode == D3DSIO_NOP || opcode == D3DSIO_PHASE) continue;
        if (++count > 64) return "";
        if (opcode == D3DSIO_DEF) {
            const float* value = (const float*)(at + 1);
            sprintf_s(text, "static const float4 c%u = { %.9g, %.9g, %.9g, %.9g };\n", at[0] & D3DSP_REGNUM_MASK, value[0], value[1], value[2], value[3]);
            constants += text;
            at += 5;
            continue;
        }

        DWORD destination = 0;
        std::string source[3];
        int sources = -1;                                       // the first register is the destination
        DWORD first_source = 0;
        for (; *at & 0x80000000 && *at != D3DSIO_END; at++, sources++) {
            if (sources == -1) destination = *at;
            else if (sources < 3) source[sources] = source_value(*at);
            if (sources == 0) first_source = *at;
        }
        const std::string name = register_name(destination);
        const DWORD number = destination & D3DSP_REGNUM_MASK;
        std::string value;
        int needed = 2;
        switch (opcode) {
            case D3DSIO_TEX:                                    // 1.4: from the coordinates of its source
                if (number > 1) return "";                      // the other textures of the game may be cube maps
                needed = version_1_4 ? 1 : 0;
                sprintf_s(text, "tex2D(s%u, i%u.xy)", number, version_1_4 ? first_source & D3DSP_REGNUM_MASK : number);
                value = text;
                break;
            case D3DSIO_TEXCOORD:
                if (version_1_4) return "";
                needed = 0;
                sprintf_s(text, "saturate(i%u)", number);
                value = text;
                break;
            case D3DSIO_MOV: needed = 1; value = source[0]; break;
            case D3DSIO_ADD: value = source[0] + " + " + source[1]; break;
            case D3DSIO_SUB: value = source[0] + " - " + source[1]; break;
            case D3DSIO_MUL: value = source[0] + " * " + source[1]; break;
            case D3DSIO_DP3: value = "dot(" + source[0] + ".xyz, " + source[1] + ".xyz).xxxx"; break;
            case D3DSIO_MAD: needed = 3; value = source[0] + " * " + source[1] + " + " + source[2]; break;
            case D3DSIO_LRP: needed = 3; value = "lerp(" + source[2] + ", " + source[1] + ", " + source[0] + ")"; break;
            case D3DSIO_CND: needed = 3; value = "(" + source[0] + " > 0.5 ? " + source[1] + " : " + source[2] + ")"; break;
            case D3DSIO_CMP: needed = 3; value = "(" + source[0] + " >= 0.0 ? " + source[1] + " : " + source[2] + ")"; break;
            default: return "";
        }
        if (name.empty() || sources != needed) return "";
        for (int i = 0; i < needed; i++) if (source[i].empty()) return "";

        const DWORD shift = (destination & D3DSP_DSTSHIFT_MASK) >> D3DSP_DSTSHIFT_SHIFT;       // 1 to 3: x2 to x8, 13 to 15: d8 to d2
        if (shift) {
            const float factor = shift <= 3 ? (float)(1 << shift) : 1.0f / (1 << (16 - shift));
            sprintf_s(text, " * %.4f", factor);
            value = "(" + value + ")" + text;
        }
        std::string mask;
        for (int i = 0; i < 4; i++) if (destination & (D3DSP_WRITEMASK_0 << i)) mask += "xyzw"[i];
        bool cut = (destination & D3DSPDM_SATURATE) != 0;
        if (cut && shift >= 1 && shift <= 3 && mask == "xyz" && opcode != D3DSIO_DP3) {
            cut_removed = true;
            cut = keep_cut;
        }
        value = "(" + value + ")." + mask;
        if (cut) value = "saturate(" + value + ")";

        // an instruction paired with the previous one (+) reads the registers as they were before both
        sprintf_s(text, "    float%u n%d = ", (unsigned)mask.size(), count);
        const std::string compute = text + value + ";\n";
        sprintf_s(text, " = n%d;\n", count);
        const std::string assign = "    " + name + "." + mask + text;
        if (!(instruction & D3DSI_COISSUE)) {
            body += pending;
            pending.clear();
        }
        body += compute;
        pending += assign;
    }
    if (!cut_removed) return "";

    std::string shader = constants, parameters, registers = "    float4 r0 = 0, r1 = 0, r2 = 0, r3 = 0, r4 = 0, r5 = 0;\n";
    for (int i = 0; i < 8; i++) {                               // the constants of 1.x are between -1 and 1
        const std::string n = std::to_string(i);
        if (constants.find("float4 c" + n + " ") != std::string::npos) continue;
        shader += "float4 k" + n + " : register(c" + n + ");\n";
        registers += "    float4 c" + n + " = clamp(k" + n + ", -1.0, 1.0);\n";
    }
    for (int i = 0; i < 6; i++) {
        const std::string n = std::to_string(i);
        shader += "sampler2D s" + n + " : register(s" + n + ");\n";
        parameters += ", float4 i" + n + " : TEXCOORD" + n;
        registers += "    float4 t" + n + " = 0;\n";
    }
    return shader + "float4 main(float4 v0 : COLOR0, float4 v1 : COLOR1" + parameters + ") : COLOR\n{\n" + registers + body + pending
         + "    return float4(max(r0.xyz, 0.0), saturate(r0.w));\n}\n";
}

// The shader of all the particles: their picture multiplied by their color, then by the fog and the unexplored part
static bool draws_particles(const DWORD* code) {
    static const DWORD expected[] = { D3DSIO_TEX, D3DSIO_MUL, D3DSIO_MUL, D3DSIO_MUL };
    if (code[0] != D3DPS_VERSION(1, 1)) return false;
    size_t count = 0;
    DWORD last = 0;
    for (const DWORD* at = code + 1; *at != D3DSIO_END; ) {
        const DWORD opcode = *at & D3DSI_OPCODE_MASK, comment = (*at & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
        at++;
        if (opcode == D3DSIO_COMMENT) { at += comment; continue; }
        if (opcode == D3DSIO_NOP) continue;
        if (count >= ARRAYSIZE(expected) || opcode != expected[count++]) return false;
        for (; *at & 0x80000000 && *at != D3DSIO_END; at++) last = *at;
    }
    return count == ARRAYSIZE(expected) && source_value(last) == "v1.wwww";
}

void FullRange::on_create_shader(const DWORD* code, IDirect3DPixelShader9* shader) {
    // the address may be the one of a shader the game has freed
    auto known = uncut_shaders.find(shader);
    if (known != uncut_shaders.end()) {
        if (current == &known->second) current = nullptr;
        release_uncut(known->second);
        uncut_shaders.erase(known);
    }
    if (draws_particles(code)) uncut_shaders[shader].particles = true;
    const std::string source = translate_shader(code, false);
    if (source.empty()) return;
    IDirect3DPixelShader9* other = nullptr;
    if (ID3DBlob* compiled = compile_shader(source, "main", "ps_2_0")) {
        if (SUCCEEDED(device->CreatePixelShader((const DWORD*)compiled->GetBufferPointer(), &other))) {
            Uncut& uncut = uncut_shaders[shader];
            uncut.shader = other;
            uncut.source = source;
        }
        compiled->Release();
    }
}

HRESULT FullRange::set_shader(IDirect3DPixelShader9* shader) {
    if (!active) return device->SetPixelShader(shader);
    if (shader != game_shader) {
        if (shader) shader->AddRef();
        release(game_shader);
        game_shader = shader;
    }
    auto known = uncut_shaders.find(shader);
    current = known != uncut_shaders.end() ? &known->second : nullptr;
    return device->SetPixelShader(current && current->shader ? current->shader : shader);
}

void FullRange::release_uncut(Uncut& uncut) {
    release(uncut.shader);
    release(uncut.ground);
    release(uncut.model);
    release(uncut.soft);
    release(uncut.light);
    release(uncut.veil);
}

// ---------------------------------------------------------------- terrain and models

static const UINT GROUND_CONSTANT = 20;         // the shaders of the game stop at 7
static const char* const TEXTURE_READ = "tex2D(s0, i0.xy)";
static const char* const SHADOW_READ = "tex2D(s1, i1.xy)";

static const char* const SHADOW_TEST = "r0.wwww > 0.5";

// The shaders that compare the image of the shadows (alpha: height) with the height of the pixel
static bool receives_shadows(const std::string& source) {
    return source.find(SHADOW_READ) != std::string::npos && source.find("(t1.xyzw + (-t2.zzzz)) * 4.0000).w") != std::string::npos
        && source.find("(saturate(i2)).xyzw") != std::string::npos && source.find(SHADOW_TEST) != std::string::npos;
}

static void soften_shadows(std::string& source) {
    if (!receives_shadows(source) || shader_setting("SHADOW_SOFT") <= 0) return;
    source.replace(source.find(SHADOW_READ), strlen(SHADOW_READ), "soft_shadow(s1, i1.xy, i2.z)");
    source.replace(source.find(SHADOW_TEST), strlen(SHADOW_TEST), "false");         // done by soft_shadow
}

// Sets the scale of the image of the shadows, for `soft_shadow`: from the constants of the game's vertex shaders
void set_shadow_scale(IDirect3DDevice9* device) {
    static float softness;
    static int version = -1;
    if (version != shader_version()) version = shader_version(), softness = shader_setting("SHADOW_SOFT");
    float game[4][4];                           // height, y, x, size and offset
    device->GetVertexShaderConstantF(24, game[0], 4);
    float length[3];
    for (int i = 0; i < 3; i++) length[i] = sqrtf(game[i][0] * game[i][0] + game[i][1] * game[i][1] + game[i][2] * game[i][2]);
    float scale[8] = { length[2] * fabsf(game[3][0]), length[1] * fabsf(game[3][1]), 0, 0, 0.46f, 0.33f, 0.95f, 0.20f };
    if (length[0] > 1e-6f) scale[2] = 1.0f / length[0];
    scale[3] = scale[2] * 0.045f * softness;     // as if the sun was 5 degrees wide (it is 0.5)
    device->SetPixelShaderConstantF(28, scale, 2);
}

// The image is read many times: without the anisotropic filter, which costs more and brings nothing here
void FullRange::set_shadow_reading() {
    set_shadow_scale(device);
    device->GetSamplerState(1, D3DSAMP_MINFILTER, &game_shadow_filter);
    if (game_shadow_filter != D3DTEXF_LINEAR) device->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
}

// The same vertex shader (1.1), with the position of the vertex as last texture coordinate: mov oT5, v0, and its normal as
// the one before. The game computes both in the world, also for its animated models
const FullRange::Positioned& FullRange::with_position(IDirect3DVertexShader9* shader) {
    auto known = position_shaders.find(shader);
    if (known != position_shaders.end()) return known->second;
    shader->AddRef();                           // its address can't become the one of another shader
    Positioned& other = position_shaders[shader];
    UINT size = 0;
    shader->GetFunction(nullptr, &size);
    std::vector<DWORD> code(size / sizeof(DWORD));
    if (code.size() < 2 || FAILED(shader->GetFunction(code.data(), &size)) || code[0] != D3DVS_VERSION(1, 1)) return other;
    const DWORD output = 0x80000000 | (D3DSPR_TEXCRDOUT << D3DSP_REGTYPE_SHIFT) | 5, normal_output = output - 1;
    const DWORD input = 0x80000000 | (D3DSPR_INPUT << D3DSP_REGTYPE_SHIFT) | D3DSP_NOSWIZZLE;
    DWORD normal = 0;                           // its register
    bool normal_output_used = false;
    for (size_t i = 1; i < code.size() && code[i] != D3DSIO_END; i++) {
        if ((code[i] & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT && !(code[i] & 0x80000000))
            i += (code[i] & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
        else if ((code[i] & ~D3DSP_WRITEMASK_ALL) == output) return other;                     // already used
        else if ((code[i] & ~D3DSP_WRITEMASK_ALL) == normal_output) normal_output_used = true;
        else if (code[i] == D3DSIO_DCL && i + 2 < code.size()) {
            if ((code[i + 1] & 0xF000F) == D3DDECLUSAGE_NORMAL) normal = (code[i + 2] & ~D3DSP_WRITEMASK_ALL) | D3DSP_NOSWIZZLE;
            i += 2;
        }
    }
    other.has_normal = normal && !normal_output_used;
    code.back() = D3DSIO_MOV;                   // it was the end
    code.insert(code.end(), { output | D3DSP_WRITEMASK_ALL, input });
    if (other.has_normal) code.insert(code.end(), { D3DSIO_MOV, normal_output | D3DSP_WRITEMASK_ALL, normal });
    code.push_back(D3DSIO_END);
    device->CreateVertexShader(code.data(), &other.shader);
    return other;
}

bool FullRange::replace_vertex_shader(bool needs_normal) {
    device->GetVertexShader(&game_vertex);
    if (game_vertex) {
        const Positioned& other = with_position(game_vertex);
        if (other.shader && (other.has_normal || !needs_normal)) {
            device->SetVertexShader(other.shader);
            return true;
        }
    }
    release(game_vertex);
    return false;
}

bool FullRange::begin_draw() {
    if (!active || shader_source().empty()) return false;        // not loaded before the end of the first scene
    water_drawn = water.begin_draw(surface, width, height);
    if (water_drawn) return true;
    const bool mark_kept = keep_mark(), text = begin_text();
    return current && begin_own_draw() || mark_kept || text;
}

// The texts of the scene (damage numbers, gains on the map) are see-through rectangles that write the depth: the mist, the haze
// and the contact shadows showed the whole rectangle as a gray box. Drawn without the depth, then the letters
// alone (`begin_letters`): for their depth, else what the game draws later covers them, and to hide the light of the effects
// behind them, which is added at the end: the circle under the hero shone through the texts
bool FullRange::begin_text() {
    DWORD writes = FALSE, blend = FALSE, test = FALSE, from = 0, onto = 0;
    device->GetRenderState(D3DRS_ZWRITEENABLE, &writes);
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    if (!writes || !blend) return false;
    device->GetRenderState(D3DRS_ALPHATESTENABLE, &test);
    device->GetRenderState(D3DRS_SRCBLEND, &from);
    device->GetRenderState(D3DRS_DESTBLEND, &onto);
    if (test || from != D3DBLEND_ONE || onto != D3DBLEND_INVSRCALPHA) return false;
    IDirect3DSurface9* target = nullptr;
    device->GetRenderTarget(0, &target);
    text_drawn = target == surface;
    release(target);
    if (text_drawn) device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    return text_drawn;
}

static const D3DRENDERSTATETYPE LETTER_STATES[] = { D3DRS_ZWRITEENABLE, D3DRS_ALPHATESTENABLE, D3DRS_ALPHAREF, D3DRS_ALPHAFUNC,
                                                    D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_COLORWRITEENABLE };

bool FullRange::begin_letters() {
    if (!text_drawn) return false;
    for (int i = 0; i < ARRAYSIZE(LETTER_STATES); i++) device->GetRenderState(LETTER_STATES[i], &game_letters[i]);
    device->GetViewport(&game_viewport);
    static const DWORD values[] = { TRUE, TRUE, 64, D3DCMP_GREATEREQUAL, D3DBLEND_ZERO, D3DBLEND_INVSRCALPHA, 15 };
    for (int i = 0; i < ARRAYSIZE(LETTER_STATES); i++) device->SetRenderState(LETTER_STATES[i], values[i]);
    // nothing to hide before the first effect
    if (effects_drawn) device->SetRenderTarget(0, light_surface);
    else device->SetRenderState(D3DRS_COLORWRITEENABLE, 0);
    device->SetViewport(&game_viewport);                    // reset by SetRenderTarget
    return true;
}

void FullRange::end_letters() {
    if (effects_drawn) device->SetRenderTarget(0, surface);
    device->SetViewport(&game_viewport);
    for (int i = 0; i < ARRAYSIZE(LETTER_STATES); i++) device->SetRenderState(LETTER_STATES[i], game_letters[i]);
}

// The alpha of the scene marks what makes its own light (`own_light`). What only adds its light, like the circle under the
// hero, would add its alpha too: whole squares of ground were marked, and had no contact shadows nor clouds
bool FullRange::keep_mark() {
    DWORD blend = FALSE, onto = 0, writes = 0;
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    if (!blend) return false;
    device->GetRenderState(D3DRS_DESTBLEND, &onto);
    device->GetRenderState(D3DRS_COLORWRITEENABLE, &writes);
    if (onto != D3DBLEND_ONE || !(writes & D3DCOLORWRITEENABLE_ALPHA)) return false;
    // only in the scene: in the image of the shadows, the alpha is the height of what casts them
    IDirect3DSurface9* target = nullptr;
    device->GetRenderTarget(0, &target);
    const bool in_scene = target == surface;
    release(target);
    if (!in_scene) return false;
    game_color_write = writes;
    device->SetRenderState(D3DRS_COLORWRITEENABLE, writes & ~D3DCOLORWRITEENABLE_ALPHA);
    return true;
}

bool FullRange::begin_own_draw() {
    if (current->version != shader_version()) {
        current->version = shader_version();
        current->ground_tried = current->model_tried = current->soft_tried = current->light_tried = current->veil_tried = false;
        release(current->light);
        release(current->veil);
        release(current->ground);
        release(current->model);
        release(current->soft);
    }
    if (current->particles) return begin_effect();
    return begin_ground() || begin_model() || begin_effect() || begin_soft_shadow();
}

static const DWORD DEPTH_SAMPLER = 3;
static const D3DSAMPLERSTATETYPE DEPTH_STATES[] = { D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER, D3DSAMP_MIPFILTER };

bool FullRange::create_light() {
    if (light) return true;
    if (light_failed) return false;
    D3DCAPS9 caps;
    device->GetDeviceCaps(&caps);
    light_failed = caps.NumSimultaneousRTs < 2 || !(caps.PrimitiveMiscCaps & D3DPMISCCAPS_MRTPOSTPIXELSHADERBLENDING)
        || FAILED(device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, FORMAT, D3DPOOL_DEFAULT, &light, nullptr))
        || FAILED(light->GetSurfaceLevel(0, &light_surface));
    shader_log("effects: %s", light_failed ? "not supported by the graphics card" : "ready");
    return !light_failed;
}

// Fire, smoke and spells: the particles, all drawn with the same shader, the models that only add light and the
// transparent ones
bool FullRange::begin_effect() {
    const bool particles = current->particles;
    DWORD blend = FALSE, from = 0, onto = 0, writes = TRUE;
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    device->GetRenderState(D3DRS_SRCBLEND, &from);
    device->GetRenderState(D3DRS_DESTBLEND, &onto);
    device->GetRenderState(D3DRS_ZWRITEENABLE, &writes);
    const bool veil = !particles && from == D3DBLEND_SRCALPHA && onto == D3DBLEND_INVSRCALPHA && !receives_shadows(current->source);
    if (!blend || writes || (particles ? from != D3DBLEND_ONE || onto != D3DBLEND_INVSRCALPHA : onto != D3DBLEND_ONE && !veil)) return false;

    bool& tried = veil ? current->veil_tried : current->light_tried;
    IDirect3DPixelShader9*& shader = veil ? current->veil : current->light;
    if (!tried) {
        tried = true;
        std::string source = current->source;
        const std::string head = "float4 main(", tail = ") : COLOR\n{", result = "return float4(max(r0.xyz, 0.0), saturate(r0.w))";
        const size_t start = source.find(head), at = source.find(result);
        if (!particles && start != std::string::npos && at != std::string::npos) {
            source.replace(at, result.size(), veil ? "return effect_veil(float4(max(r0.xyz, 0.0), saturate(r0.w)))" : "return effect_light(float4(max(r0.xyz, 0.0), saturate(r0.w)))");
            source.replace(source.find(tail), tail.size(), ")\n{");
            source.replace(start, head.size(), "Effect main(");
        }
        if (shader_setting("EFFECTS") > 0 && (particles || at != std::string::npos))
            if (ID3DBlob* compiled = compile_shader("#define EFFECT_SHADER\n" + shader_source() + "\n" + (particles ? "" : source), particles ? "ParticlePS" : "main", "ps_2_a")) {
                device->CreatePixelShader((const DWORD*)compiled->GetBufferPointer(), &shader);
                compiled->Release();
            }
        shader_log("%s: %s", particles ? "particles" : veil ? "transparent models" : "shining models", shader ? "ready" : "drawn as in the game");
    }
    const SceneEffect::Depth depth = effect.depth();
    if (!shader || !depth.texture) return false;

    IDirect3DSurface9 *target = nullptr, *used = nullptr;
    device->GetRenderTarget(0, &target);
    device->GetDepthStencilSurface(&used);
    const bool in_scene = target == surface && used == depth.surface;
    release(target);
    release(used);
    if (!in_scene || !create_light()) return false;
    if (particles) {
        if (!replace_vertex_shader(false)) return false;
        float constants[6][4];
        device->GetVertexShaderConstantF(10, constants[0], 4);          // of the camera
        memcpy(constants[2], constants[3], sizeof constants[2]);        // the depth is not needed
        const float reading[4] = { depth.projection[2], depth.projection[3], 1.0f / width, 1.0f / height };
        memcpy(constants[3], reading, sizeof reading);
        device->SetPixelShaderConstantF(GROUND_CONSTANT, constants[0], 4);
        device->GetTexture(DEPTH_SAMPLER, &game_texture);
        device->SetTexture(DEPTH_SAMPLER, depth.texture);
        static const DWORD values[] = { D3DTADDRESS_CLAMP, D3DTADDRESS_CLAMP, D3DTEXF_POINT, D3DTEXF_POINT, D3DTEXF_NONE };
        for (int i = 0; i < ARRAYSIZE(DEPTH_STATES); i++) {
            device->GetSamplerState(DEPTH_SAMPLER, DEPTH_STATES[i], &game_sampler[i]);
            device->SetSamplerState(DEPTH_SAMPLER, DEPTH_STATES[i], values[i]);
        }
        device->GetRenderState(D3DRS_ALPHATESTENABLE, &game_alpha_test);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);           // would cut what fades
    }
    if (!effects_drawn) device->ColorFill(light_surface, nullptr, 0);
    effects_drawn = effect_drawn = true;
    device->SetRenderTarget(1, light_surface);
    device->SetPixelShader(shader);
    return true;
}

// Fading models, roads and other things over the ground
bool FullRange::begin_soft_shadow() {
    if (!current->soft_tried) {
        current->soft_tried = true;
        std::string source = current->source;
        soften_shadows(source);
        if (source != current->source) {
            if (ID3DBlob* compiled = compile_shader("#define SHADOW_SHADER\n" + shader_source() + "\n" + source, "main", "ps_2_a")) {
                device->CreatePixelShader((const DWORD*)compiled->GetBufferPointer(), &current->soft);
                compiled->Release();
            }
            shader_log("soft shadows: %s", current->soft ? "ready" : "drawn as in the game");
        }
    }
    if (!current->soft) return false;
    set_shadow_reading();
    device->SetPixelShader(current->soft);
    return true;
}

// The random values of `smooth_noise`
bool FullRange::create_noise() {
    if (noise) return true;
    const UINT SIZE = 256;
    D3DLOCKED_RECT data;
    if (FAILED(device->CreateTexture(SIZE, SIZE, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &noise, nullptr))) return false;
    if (FAILED(noise->LockRect(0, &data, nullptr, 0))) {
        release(noise);
        return false;
    }
    unsigned random = 20261229;
    for (UINT y = 0; y < SIZE; y++)
        for (UINT x = 0; x < SIZE; x++) {
            random = random * 1664525u + 1013904223u;
            ((DWORD*)((BYTE*)data.pBits + y * data.Pitch))[x] = 0xFF000000 | (random >> 24) * 0x010101;
        }
    noise->UnlockRect(0);
    return true;
}

// The terrain is drawn in layers, each one with the transparency of its vertices over the ones below. Its textures have no
// transparency (DXT1) and repeat: nothing else is drawn this way, except a few fading models, which get some relief too
bool FullRange::begin_ground() {
    if (current->source.find("s1,") == std::string::npos) return false;      // s1: receives shadows
    DWORD blend, address;
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    device->GetSamplerState(0, D3DSAMP_ADDRESSU, &address);
    if (!blend || address != D3DTADDRESS_WRAP) return false;

    D3DSURFACE_DESC desc = {};
    IDirect3DBaseTexture9* image = nullptr;
    device->GetTexture(0, &image);
    if (image && image->GetType() == D3DRTYPE_TEXTURE && image->GetLevelCount() > 1) ((IDirect3DTexture9*)image)->GetLevelDesc(0, &desc);
    release(image);
    if (desc.Format != D3DFMT_DXT1 || desc.Width < 512) return false;

    if (!current->ground_tried) {
        current->ground_tried = true;
        std::string source = current->source;
        const size_t at = source.find(TEXTURE_READ);
        if (at != std::string::npos && shader_setting("GROUND") > 0) {
            source.replace(at, strlen(TEXTURE_READ), "ground(s0, i0.xy, i5.xy)");
            const std::string result = "return float4(max(r0.xyz, 0.0), saturate(r0.w))";
            if (const size_t end = source.find(result); end != std::string::npos)
                source.replace(end, result.size(), "return ground_lit(float4(max(r0.xyz, 0.0), saturate(r0.w)), v0.rgb)");
            soften_shadows(source);
            if (ID3DBlob* compiled = compile_shader("#define GROUND_SHADER\n" + shader_source() + "\n" + source, "main", "ps_2_a")) {
                device->CreatePixelShader((const DWORD*)compiled->GetBufferPointer(), &current->ground);
                compiled->Release();
            }
            shader_log("ground: %s", current->ground ? "ready" : "drawn as in the game");
        }
    }
    if (!current->ground || !create_noise()) return false;
    if (!replace_vertex_shader(false)) return false;

    ground_drawn = true;
    device->GetTexture(DEPTH_SAMPLER, &game_texture);
    device->SetTexture(DEPTH_SAMPLER, noise);
    static const DWORD values[] = { D3DTADDRESS_WRAP, D3DTADDRESS_WRAP, D3DTEXF_LINEAR, D3DTEXF_LINEAR, D3DTEXF_NONE };
    for (int i = 0; i < ARRAYSIZE(DEPTH_STATES); i++) {
        device->GetSamplerState(DEPTH_SAMPLER, DEPTH_STATES[i], &game_sampler[i]);
        device->SetSamplerState(DEPTH_SAMPLER, DEPTH_STATES[i], values[i]);
    }

    // the textures follow the axes of the map, and the relief is lit by its sun
    const GameScene& place = shown_game_scene();
    const float slope = place.has_sun ? hypotf(place.sunlight[0], place.sunlight[1]) : 0;
    const float constants[2][4] = {
        { slope > 0.05f ? -place.sunlight[0] / slope : 0.7f, slope > 0.05f ? -place.sunlight[1] / slope : 0.7f, 0, 0 },
        { 1.0f / desc.Width, 1.0f / desc.Height, (float)desc.Width, (float)desc.Height },
    };
    device->SetPixelShaderConstantF(GROUND_CONSTANT, constants[0], 2);
    set_shadow_reading();
    device->SetPixelShader(current->ground);
    return true;
}

// The material of a texture. The game does not have one: the textures are known by their content, listed by gen_materials.py
struct TextureMaterial {
    int material = -1;                              // in MATERIALS, -1: drawn as in the game
    bool metal = false, gold = false, skin = false; // what the texture may hold besides, found by its color
    bool horse = false;                             // horse of a knight: its coat is as gray as its armor, never metal
    bool lava = false;                              // drawn by Water
};

static const char* const MATERIALS[] = { "STONE", "CLOTH", "LEATHER", "SKIN", "SCALES", "FUR", "BONE", "WOOD", "CRYSTAL", "ICE", "LEAVES", "METAL" };
static const int STONE = 0, SKIN = 3, METAL = 11, MATERIAL_COUNT = 12;

// The values of a MATERIAL_* line of the .fx, read again when it changes
static const float* material_values(int material) {
    static float values[MATERIAL_COUNT][8];
    static int version = -1;
    if (version != shader_version()) {
        version = shader_version();
        for (int i = 0; i < MATERIAL_COUNT; i++) {
            float* v = values[i];
            const std::string name = std::string("#define MATERIAL_") + MATERIALS[i] + " ";
            const size_t at = shader_source().find(name);
            if (at == std::string::npos || sscanf_s(shader_source().c_str() + at + name.size(), "%f , %f , %f , %f , %f , %f", v, v + 1, v + 2, v + 3, v + 4, v + 5) != 6)
                shader_log("MATERIAL_%s: 6 numbers expected", MATERIALS[i]);
        }
    }
    return values[material];
}

// "<hash> <material> [metal] [gold] [skin] [horse] [lava]    # <image>"
static std::map<unsigned long long, TextureMaterial> read_materials() {
    std::map<unsigned long long, TextureMaterial> known;
    char path[MAX_PATH], line[512];
    path_next_to_dll("H5X_Materials.txt", path, MAX_PATH);
    FILE* file = nullptr;
    if (!fopen_s(&file, path, "r") && file) {
        while (fgets(line, sizeof line, file)) {
            if (char* comment = strchr(line, '#')) *comment = 0;
            char* next = nullptr;
            const char* word = strtok_s(line, " \t\r\n", &next);
            if (!word) continue;
            TextureMaterial& found = known[_strtoui64(word, nullptr, 16)];
            while ((word = strtok_s(nullptr, " \t\r\n", &next)) != nullptr) {
                if (found.material < 0) for (int i = 0; i < MATERIAL_COUNT; i++) if (!_stricmp(word, MATERIALS[i])) found.material = i;
                if (!_stricmp(word, "metal")) found.metal = true;
                if (!_stricmp(word, "gold") || !_stricmp(word, "metal")) found.gold = true;
                if (!_stricmp(word, "skin")) found.skin = true;
                if (!_stricmp(word, "horse")) found.horse = true;
                if (!_stricmp(word, "lava")) found.lava = true;
            }
        }
        fclose(file);
    }
    shader_log("H5X_Materials.txt: %u textures", (unsigned)known.size());
    return known;
}

// The answer is kept on the texture
static TextureMaterial material_of(IDirect3DTexture9* texture) {
    static const GUID KIND = { 0x5b3c1e90, 0x7a52, 0x4d0e, { 0x9c, 0x11, 0x48, 0x35, 0x58, 0x4d, 0x61, 0x74 } };
    static const std::map<unsigned long long, TextureMaterial> known = read_materials();
    TextureMaterial found;
    DWORD size = sizeof found;
    if (SUCCEEDED(texture->GetPrivateData(KIND, &found, &size))) return found;

    D3DSURFACE_DESC desc = {};
    const DWORD levels = texture->GetLevelCount();
    DWORD level = 0;
    texture->GetLevelDesc(0, &desc);
    while (max(desc.Width, desc.Height) > 64 && level + 1 < levels) texture->GetLevelDesc(++level, &desc);
    UINT row = 0, rows = desc.Height;
    if (desc.Format == D3DFMT_DXT1 || desc.Format == D3DFMT_DXT3 || desc.Format == D3DFMT_DXT5) {
        row = (desc.Width + 3) / 4 * (desc.Format == D3DFMT_DXT1 ? 8 : 16);
        rows = (desc.Height + 3) / 4;
    } else if (desc.Format == D3DFMT_A8R8G8B8 || desc.Format == D3DFMT_X8R8G8B8) row = desc.Width * 4;
    D3DLOCKED_RECT data;
    if (row && desc.Pool != D3DPOOL_DEFAULT && SUCCEEDED(texture->LockRect(level, &data, nullptr, D3DLOCK_READONLY))) {
        unsigned long long hash = 0xCBF29CE484222325ull;
        for (UINT y = 0; y < rows; y++)
            for (UINT x = 0; x < row; x++) hash = (hash ^ ((const BYTE*)data.pBits)[y * data.Pitch + x]) * 0x100000001B3ull;
        texture->UnlockRect(level);
        const auto entry = known.find(hash);
        if (entry == known.end()) found.material = STONE;
        else found = entry->second;
    } else found.material = STONE;
    texture->SetPrivateData(KIND, &found, sizeof found, 0);
    return found;
}

// The orange fog in the pit of the Fortress town hides the rocks in its lake of lava, flat next to our crust
void FullRange::darken_fog() {
    static float light = 1;
    static int version = -1;
    if (version != shader_version()) {
        version = shader_version();
        light = shader_setting("LAVA") > 0 ? min(max(shader_setting("LAVA_TOWN_PIT"), 0.0f), 1.0f) : 1.0f;
    }
    const float part = 1 - (1 - light) * shown_game_scene().places[PLACE_FORTRESS];
    fog_darkened = part < 1;
    if (!fog_darkened) return;
    device->GetRenderState(D3DRS_FOGCOLOR, &game_fog_color);
    // browner than the one of the game: only darker, it turns to a pure red
    const float color[3] = { (float)(game_fog_color >> 16 & 255), (float)(game_fog_color >> 8 & 255), (float)(game_fog_color & 255) };
    const float gray = (color[0] * 0.30f + color[1] * 0.59f + color[2] * 0.11f) * (1 - part) * 0.6f;
    DWORD mixed[3];
    for (int i = 0; i < 3; i++) mixed[i] = (DWORD)min((color[i] * (1 - (1 - part) * 0.6f) + gray) * part, 255.0f);
    device->SetRenderState(D3DRS_FOGCOLOR, (game_fog_color & 0xFF000000) | mixed[0] << 16 | mixed[1] << 8 | mixed[2]);
}

bool is_lava(IDirect3DTexture9* texture) {
    return material_of(texture).lava;
}

// Everything else that is solid. Fading or see-through things (spells, decals, selection circles) don't write the depth
bool FullRange::begin_model() {
    if (!current->model_tried) {
        current->model_tried = true;
        std::string source = current->source;
        const std::string result = "return float4(max(r0.xyz, 0.0), saturate(r0.w))";
        const size_t at = source.find(result);
        if (at != std::string::npos && source.find(TEXTURE_READ) != std::string::npos && shader_setting("MODEL") > 0) {
            // what makes its own light (lava, never in the shadow, evenly lit) has an alpha above 1: no contact shadows on it
            source.replace(at, result.size(), std::string("return float4(model(s0, i0.xy, max(r0.xyz, 0.0), i4.xyz, i5.xyz), saturate(r0.w)")
                + (receives_shadows(source) ? "" : " + own_light(v0.rgb, v1.rgb, r0)") + ")");
            const std::string read = TEXTURE_READ;
            source.replace(source.find(read), read.size(), "model_color(s0, i0.xy)");
            soften_shadows(source);
            if (ID3DBlob* compiled = compile_shader("#define MODEL_SHADER\n" + shader_source() + "\n" + source, "main", "ps_2_a")) {
                device->CreatePixelShader((const DWORD*)compiled->GetBufferPointer(), &current->model);
                compiled->Release();
            }
            shader_log("models: %s", current->model ? "ready" : "drawn as in the game");
        }
    }
    DWORD depth;
    if (!current->model || FAILED(device->GetRenderState(D3DRS_ZWRITEENABLE, &depth)) || !depth) return false;

    TextureMaterial look;
    look.material = STONE;
    IDirect3DBaseTexture9* image = nullptr;
    device->GetTexture(0, &image);
    if (image && image->GetType() == D3DRTYPE_TEXTURE) look = material_of((IDirect3DTexture9*)image);
    release(image);
    if (look.material < 0 || !replace_vertex_shader(true)) return false;

    float constants[7][4];
    device->GetVertexShaderConstantF(9, constants[0], 1);       // the camera
    device->GetVertexShaderConstantF(15, constants[1], 1);      // side of the sun
    memcpy(constants[2], material_values(look.material), sizeof(float) * 8);
    memcpy(constants[4], material_values(SKIN), sizeof(float) * 8);
    constants[6][0] = look.metal || look.material == METAL ? 1.0f : 0.0f;
    constants[6][1] = look.gold || look.material == METAL ? 1.0f : 0.0f;
    constants[6][2] = look.skin ? 1.0f : 0.0f;
    constants[6][3] = look.material == METAL ? 0.6f : look.horse ? -1.0f : 0.0f;     // paint and leather straps on the armour textures
    device->SetPixelShaderConstantF(GROUND_CONSTANT, constants[0], 7);
    set_shadow_reading();
    darken_fog();
    device->SetPixelShader(current->model);
    return true;
}

void FullRange::end_draw() {
    if (water_drawn) {
        water.end_draw();
        return;
    }
    if (game_color_write) device->SetRenderState(D3DRS_COLORWRITEENABLE, game_color_write);
    game_color_write = 0;
    if (text_drawn) device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    text_drawn = false;
    if (!current) return;           // the shader of the game was left in place
    const bool sampler_used = ground_drawn || effect_drawn && current->particles;
    if (effect_drawn) device->SetRenderTarget(1, nullptr);
    if (sampler_used) {
        device->SetTexture(DEPTH_SAMPLER, game_texture);
        release(game_texture);
        for (int i = 0; i < ARRAYSIZE(DEPTH_STATES); i++) device->SetSamplerState(DEPTH_SAMPLER, DEPTH_STATES[i], game_sampler[i]);
        if (effect_drawn) device->SetRenderState(D3DRS_ALPHATESTENABLE, game_alpha_test);
    }
    ground_drawn = effect_drawn = false;
    device->SetPixelShader(current->shader ? current->shader : game_shader);
    if (fog_darkened) device->SetRenderState(D3DRS_FOGCOLOR, game_fog_color);
    fog_darkened = false;
    if (game_shadow_filter != D3DTEXF_LINEAR) device->SetSamplerState(1, D3DSAMP_MINFILTER, game_shadow_filter);
    if (game_vertex) device->SetVertexShader(game_vertex);
    release(game_vertex);
}

// ---------------------------------------------------------------- image

bool FullRange::create() {
    D3DSURFACE_DESC desc;
    screen->GetDesc(&desc);
    if (texture && desc.Width == width && desc.Height == height) return true;
    release(surface);
    release(texture);
    release(light_surface);
    release(light);
    width = desc.Width;
    height = desc.Height;
    IDirect3D9* direct3d = nullptr;
    device->GetDirect3D(&direct3d);
    const char* problem = nullptr;
    if (desc.MultiSampleType != D3DMULTISAMPLE_NONE) problem = "not available with antialiasing";
    else if (FAILED(direct3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, desc.Format,
                                                D3DUSAGE_RENDERTARGET | D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING, D3DRTYPE_TEXTURE, FORMAT))
             || FAILED(device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, FORMAT, D3DPOOL_DEFAULT, &texture, nullptr))
             || FAILED(texture->GetSurfaceLevel(0, &surface))) problem = "not supported by the graphics card";
    release(direct3d);
    shader_log("light tones, %ux%u, %u shaders: %s", width, height, (unsigned)uncut_shaders.size(), problem ? problem : "kept");
    failed = problem != nullptr;
    return !failed;
}

// Changes the render target when it is `from`. The viewport and scissor of the game stay
void FullRange::bind(IDirect3DSurface9* from, IDirect3DSurface9* to) {
    IDirect3DSurface9* target = nullptr;
    device->GetRenderTarget(0, &target);
    if (target == from) {
        D3DVIEWPORT9 viewport;
        RECT scissor;
        device->GetViewport(&viewport);
        device->GetScissorRect(&scissor);
        device->SetRenderTarget(0, to);
        device->SetViewport(&viewport);
        device->SetScissorRect(&scissor);
    }
    release(target);
}

void FullRange::begin() {
    if (active || failed) return;
    IDirect3DSurface9* back_buffer = nullptr;
    if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back_buffer))) return;
    screen = back_buffer;
    // what is already on the screen may stay visible around or behind the scene
    if (create() && SUCCEEDED(device->StretchRect(screen, nullptr, surface, nullptr, D3DTEXF_NONE))) {
        bind(screen, surface);
        active = true;
        effects_drawn = false;
        water.begin_scene();
        IDirect3DPixelShader9* shader = nullptr;
        device->GetPixelShader(&shader);
        set_shader(shader);
        release(shader);
    }
    release(back_buffer);
}

IDirect3DTexture9* FullRange::end() {
    if (!active) return nullptr;
    active = false;
    current = nullptr;
    bind(surface, screen);
    device->SetPixelShader(game_shader);
    release(game_shader);
    return texture;
}

void FullRange::copy_to_screen() {
    IDirect3DSurface9* back_buffer = nullptr;
    if (surface && SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back_buffer)))
        device->StretchRect(surface, nullptr, back_buffer, nullptr, D3DTEXF_NONE);
    release(back_buffer);
}

FullRange::~FullRange() {
    release_all();
    release(noise);
    for (auto& shader : uncut_shaders) release_uncut(shader.second);
    for (auto& shader : position_shaders) {
        shader.first->Release();
        release(shader.second.shader);
    }
}

void FullRange::release_all() {
    active = failed = light_failed = effects_drawn = false;
    release(light_surface);
    release(light);
    water.release_all();
    current = nullptr;
    release(game_shader);
    release(surface);
    release(texture);
}
