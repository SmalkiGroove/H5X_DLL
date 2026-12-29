#include <windows.h>
#include <stdio.h>
#include <string>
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

void FullRange::on_create_shader(const DWORD* code, IDirect3DPixelShader9* shader) {
    // the address may be the one of a shader the game has freed
    auto known = uncut_shaders.find(shader);
    if (known != uncut_shaders.end()) {
        known->second->Release();
        uncut_shaders.erase(known);
    }
    const std::string source = translate_shader(code, false);
    if (source.empty()) return;
    IDirect3DPixelShader9* other = nullptr;
    if (ID3DBlob* compiled = compile_shader(source, "main", "ps_2_0")) {
        if (SUCCEEDED(device->CreatePixelShader((const DWORD*)compiled->GetBufferPointer(), &other))) uncut_shaders[shader] = other;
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
    return device->SetPixelShader(known != uncut_shaders.end() ? known->second : shader);
}

// ---------------------------------------------------------------- image

bool FullRange::create() {
    D3DSURFACE_DESC desc;
    screen->GetDesc(&desc);
    if (texture && desc.Width == width && desc.Height == height) return true;
    release(surface);
    release(texture);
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
    for (auto& shader : uncut_shaders) shader.second->Release();
}

void FullRange::release_all() {
    active = failed = false;
    release(game_shader);
    release(surface);
    release(texture);
}
