#include <windows.h>
#include <d3dcompiler.h>
#include <math.h>
#include <map>
#include <string>
#include "SceneEffect.h"
#include "Log.h"

static const int TOGGLE_KEY = VK_F11;
static const char* const SHADER_FILE = "H5X_Shader.fx";
static const D3DFORMAT READABLE_DEPTH = (D3DFORMAT)MAKEFOURCC('I', 'N', 'T', 'Z');    // D24S8 a shader can read

// Vertex shader constants of the game (rows of the matrix: x, y, depth, distance)
static const UINT CAMERA_CONSTANT = 10, FOG_CONSTANT = 19;

template <class T> static void release(T*& object) {
    if (object) object->Release();
    object = nullptr;
}

// ---------------------------------------------------------------- shaders

static bool shader_file_time(FILETIME& time) {
    char path[MAX_PATH];
    path_next_to_dll(SHADER_FILE, path, MAX_PATH);
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &data)) return false;
    time = data.ftLastWriteTime;
    return true;
}

static std::string read_shader_file() {
    char path[MAX_PATH];
    path_next_to_dll(SHADER_FILE, path, MAX_PATH);
    std::string text;
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return text;
    DWORD size = GetFileSize(file, nullptr), read = 0;
    text.resize(size);
    if (!ReadFile(file, &text[0], size, &read, nullptr)) read = 0;
    text.resize(read);
    CloseHandle(file);
    return text;
}

static std::string read_builtin_shader() {
    HMODULE module = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)&read_builtin_shader, &module);
    HRSRC resource = FindResourceA(module, "H5X_SHADER", (LPCSTR)RT_RCDATA);
    if (!resource) return {};
    return std::string((const char*)LockResource(LoadResource(module, resource)), SizeofResource(module, resource));
}

static std::string source_in_use;
static int source_version;
const std::string& shader_source() { return source_in_use; }
int shader_version() { return source_version; }

static float read_setting(const char* name) {
    std::string text = source_in_use;
    if (text.empty()) text = read_shader_file();        // before the shaders are loaded
    if (text.empty()) text = read_builtin_shader();
    std::string define = std::string("#define ") + name + " ";
    size_t at = text.find(define);
    return at == std::string::npos ? 0.0f : (float)atof(text.c_str() + at + define.size());
}

// Asked for at every draw: kept until the shader file changes
float shader_setting(const char* name) {
    static std::map<std::string, float> known;
    static int version = -1;
    if (version != source_version) known.clear();
    version = source_version;
    auto found = known.find(name);
    if (found == known.end()) found = known.emplace(name, read_setting(name)).first;
    return found->second;
}

ID3DBlob* compile_shader(const std::string& source, const char* entry, const char* profile) {
    static pD3DCompile d3d_compile = [] {
        HMODULE compiler = LoadLibraryA("d3dcompiler_47.dll");
        if (!compiler) shader_log("d3dcompiler_47.dll not found: no effect");
        return compiler ? (pD3DCompile)GetProcAddress(compiler, "D3DCompile") : nullptr;
    }();
    if (!d3d_compile) return nullptr;
    ID3DBlob *code = nullptr, *errors = nullptr;
    HRESULT result = d3d_compile(source.data(), source.size(), SHADER_FILE, nullptr, nullptr, entry, profile,
                                 D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
    if (FAILED(result)) shader_log("%s: %s", entry, errors ? (const char*)errors->GetBufferPointer() : "compilation failed");
    release(errors);
    if (FAILED(result)) release(code);
    return code;
}

// Compiles everything first: a shader file with an error leaves the current shaders in place
bool SceneEffect::load_shaders() {
    static const char* const entries[PASS_COUNT] = { "TonePS", "BrightPS", "DownsamplePS", "BlurPS", "OcclusionPS", "ShaftsPS", "HalfSizeBlurPS", "AveragePS", "ShaftCellsPS", "CloudCellsPS", "CompositePS", "SmoothPS" };
    auto load = [this](const std::string& source) {
        IDirect3DVertexShader9* new_vertex = nullptr;
        IDirect3DPixelShader9* new_pixel[PASS_COUNT] = {};
        bool ok = false;
        if (ID3DBlob* code = compile_shader(source, "FullscreenVS", "vs_3_0")) {
            ok = SUCCEEDED(device->CreateVertexShader((const DWORD*)code->GetBufferPointer(), &new_vertex));
            code->Release();
        }
        for (int i = 0; i < PASS_COUNT && ok; i++) {
            ID3DBlob* code = compile_shader(source, entries[i], "ps_3_0");
            ok = code && SUCCEEDED(device->CreatePixelShader((const DWORD*)code->GetBufferPointer(), &new_pixel[i]));
            release(code);
        }
        if (!ok) {
            release(new_vertex);
            for (auto& shader : new_pixel) release(shader);
            return false;
        }
        release_shaders();
        vertex_shader = new_vertex;
        for (int i = 0; i < PASS_COUNT; i++) pixel_shaders[i] = new_pixel[i];
        source_in_use = source;
        source_version++;
        return true;
    };

    shaders_tried = true;
    if (shader_file_time(file_time)) {
        if (load(read_shader_file())) {
            shader_log("%s loaded", SHADER_FILE);
            return true;
        }
        shader_log("%s has errors: %s", SHADER_FILE, vertex_shader ? "keeping the previous one" : "using the built-in one");
        if (vertex_shader) return true;
    }
    bool ok = load(read_builtin_shader());
    shader_log(ok ? "built-in shader loaded" : "no usable shader: no effect");
    return ok;
}

// ---------------------------------------------------------------- resources

bool SceneEffect::create_target(Target& target, UINT width, UINT height, D3DFORMAT format) {
    target.width = width;
    target.height = height;
    return SUCCEEDED(device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT, &target.texture, nullptr))
        && SUCCEEDED(target.texture->GetSurfaceLevel(0, &target.surface));
}

bool SceneEffect::create_targets(const D3DSURFACE_DESC& screen) {
    release_targets();
    screen_desc = screen;
    auto part = [](UINT size, UINT divisor) { return max(size / divisor, 1u); };
    UINT w4 = part(screen.Width, 4), h4 = part(screen.Height, 4), w16 = part(screen.Width, 16), h16 = part(screen.Height, 16);
    bool ok = create_target(scene, screen.Width, screen.Height, screen.Format)
           && create_target(graded, screen.Width, screen.Height, screen.Format);
    for (D3DFORMAT format : { D3DFMT_A16B16G16R16F, D3DFMT_A8R8G8B8 }) {
        if (!ok) break;
        for (Target* target : { &near_bloom, &near_temp, &wide_bloom, &wide_temp }) {
            release(target->surface);
            release(target->texture);
        }
        if (create_target(near_bloom, w4, h4, format) && create_target(near_temp, w4, h4, format)
            && create_target(wide_bloom, w16, h16, format) && create_target(wide_temp, w16, h16, format)) break;
        if (format == D3DFMT_A8R8G8B8) ok = false;
    }
    // red: light left, green: distance, for the blur to stop at the edges, blue: light shafts
    UINT w2 = part(screen.Width, 2), h2 = part(screen.Height, 2);
    ok = ok && create_target(occlusion, w2, h2, D3DFMT_G16R16F) && create_target(half_size, w2, h2, D3DFMT_A16B16G16R16F)
            && create_target(half_temp, w2, h2, D3DFMT_A16B16G16R16F) && create_target(average, 1, 1, D3DFMT_G16R16F)
            && create_target(shaft_cells, 128, 64, D3DFMT_A32B32G32R32F) && create_target(cloud_cells, 64, 64, D3DFMT_G16R16F);
    static const D3DVERTEXELEMENT9 elements[] = {
        { 0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    ok = ok && SUCCEEDED(device->CreateVertexDeclaration(elements, &vertex_format))
            && SUCCEEDED(device->CreateStateBlock(D3DSBT_ALL, &saved_state));
    shader_log("%ux%u, format %d, antialiasing %d: %s", screen.Width, screen.Height, screen.Format, screen.MultiSampleType,
               ok ? "ready" : "could not create the textures, no effect");
    if (!ok) release_targets();
    targets_failed = !ok;
    return ok;
}

void SceneEffect::release_targets() {
    for (Target* target : { &scene, &graded, &near_bloom, &near_temp, &wide_bloom, &wide_temp, &occlusion, &half_size, &half_temp, &average, &shaft_cells, &cloud_cells }) {
        release(target->surface);
        release(target->texture);
    }
    release(saved_state);
    release(vertex_format);
    targets_failed = false;
}

void SceneEffect::release_all() {
    release_targets();
    release_shaders();
    release(depth_buffer.surface);
    release(depth_buffer.texture);
}

void SceneEffect::before_reset() {
    release_targets();
    if (depth_buffer.surface) device->SetDepthStencilSurface(nullptr);
    release(depth_buffer.surface);
    release(depth_buffer.texture);
    has_camera = false;
}

void SceneEffect::replace_depth_buffer() {
    IDirect3DSurface9* depth = nullptr;
    if (FAILED(device->GetDepthStencilSurface(&depth)) || !depth) return;
    D3DSURFACE_DESC desc;
    depth->GetDesc(&desc);
    release(depth);
    const char* problem = nullptr;
    if (desc.MultiSampleType != D3DMULTISAMPLE_NONE) problem = "not available with antialiasing";
    else if (FAILED(device->CreateTexture(desc.Width, desc.Height, 1, D3DUSAGE_DEPTHSTENCIL, READABLE_DEPTH, D3DPOOL_DEFAULT,
                                          &depth_buffer.texture, nullptr))
             || FAILED(depth_buffer.texture->GetSurfaceLevel(0, &depth_buffer.surface))
             || FAILED(device->SetDepthStencilSurface(depth_buffer.surface))) {
        problem = "not supported by the graphics card";
        release(depth_buffer.surface);
        release(depth_buffer.texture);
    }
    depth_buffer.width = desc.Width;
    depth_buffer.height = desc.Height;
    shader_log("depth effects, %ux%u: %s", desc.Width, desc.Height, problem ? problem : "ready");
}

void SceneEffect::on_vertex_constants(UINT start, const float* data, UINT count) {
    if (start <= FOG_CONSTANT && start + count >= FOG_CONSTANT + 2) memcpy(fog, data + (FOG_CONSTANT - start) * 4, sizeof fog);
    if (start > CAMERA_CONSTANT || start + count < CAMERA_CONSTANT + 4) return;

    // The matrix is the camera placement times the projection: the distance row is the unit vector the camera looks
    // along, which gives back the projection. The interface and the shadows use matrices without perspective.
    const float (*rows)[4] = (const float (*)[4])(data + (CAMERA_CONSTANT - start) * 4);
    auto dot = [&](int a, int b) { return rows[a][0] * rows[b][0] + rows[a][1] * rows[b][1] + rows[a][2] * rows[b][2]; };
    if (fabsf(dot(3, 3) - 1.0f) > 0.01f) return;
    float depth_scale = dot(2, 3), offset = rows[2][3] - depth_scale * rows[3][3];
    float x = dot(0, 3), y = dot(1, 3), x_scale = dot(0, 0) - x * x, y_scale = dot(1, 1) - y * y;
    if (depth_scale < 0.9f || offset >= 0 || x_scale <= 0 || y_scale <= 0) return;
    projection[0] = sqrtf(x_scale);
    projection[1] = sqrtf(y_scale);
    projection[2] = depth_scale;
    projection[3] = offset;
    center[0] = x;
    center[1] = y;

    // Its placement in the world: the rows without the projection are the directions of the camera
    camera.scale[0] = projection[0], camera.scale[1] = projection[1];
    camera.center[0] = x, camera.center[1] = y;
    float side = (rows[0][3] - x * rows[3][3]) / projection[0], above = (rows[1][3] - y * rows[3][3]) / projection[1];
    for (int i = 0; i < 3; i++) {
        camera.forward[i] = rows[3][i];
        camera.right[i] = (rows[0][i] - x * rows[3][i]) / projection[0];
        camera.up[i] = (rows[1][i] - y * rows[3][i]) / projection[1];
    }
    for (int i = 0; i < 3; i++)
        camera.position[i] = -(camera.right[i] * side + camera.up[i] * above + camera.forward[i] * rows[3][3]);
    has_camera = true;
}

void SceneEffect::release_shaders() {
    release(vertex_shader);
    for (auto& shader : pixel_shaders) release(shader);
}

// ---------------------------------------------------------------- drawing

void SceneEffect::set_states() {
    static const DWORD states[][2] = {
        { D3DRS_ZENABLE, D3DZB_FALSE }, { D3DRS_ZWRITEENABLE, FALSE }, { D3DRS_ALPHABLENDENABLE, FALSE },
        { D3DRS_SEPARATEALPHABLENDENABLE, FALSE }, { D3DRS_ALPHATESTENABLE, FALSE }, { D3DRS_STENCILENABLE, FALSE },
        { D3DRS_CULLMODE, D3DCULL_NONE }, { D3DRS_FILLMODE, D3DFILL_SOLID }, { D3DRS_FOGENABLE, FALSE },
        { D3DRS_SCISSORTESTENABLE, FALSE }, { D3DRS_CLIPPLANEENABLE, 0 }, { D3DRS_SRGBWRITEENABLE, FALSE },
        { D3DRS_MULTISAMPLEMASK, 0xFFFFFFFF }, { D3DRS_WRAP0, 0 },
        { D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE },
    };
    for (auto& state : states) device->SetRenderState((D3DRENDERSTATETYPE)state[0], state[1]);
    for (DWORD sampler = 0; sampler < 9; sampler++) {
        device->SetSamplerState(sampler, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        device->SetSamplerState(sampler, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        D3DTEXTUREFILTERTYPE filter = sampler < 3 ? D3DTEXF_LINEAR : D3DTEXF_POINT;     // 3 to 8: depth, half size, average, shafts, scene as drawn, clouds
        device->SetSamplerState(sampler, D3DSAMP_MINFILTER, filter);
        device->SetSamplerState(sampler, D3DSAMP_MAGFILTER, filter);
        device->SetSamplerState(sampler, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        device->SetSamplerState(sampler, D3DSAMP_MIPMAPLODBIAS, 0);
        device->SetSamplerState(sampler, D3DSAMP_MAXMIPLEVEL, 0);
        device->SetSamplerState(sampler, D3DSAMP_SRGBTEXTURE, FALSE);
    }
    device->SetVertexDeclaration(vertex_format);
    device->SetVertexShader(vertex_shader);
    device->SetStreamSourceFreq(0, 1);
}

void SceneEffect::draw(Pass pass, const Target& destination, const Target& source, float direction_x, float direction_y) {
    device->SetRenderTarget(0, destination.surface);     // also sets the viewport to the whole target
    device->SetTexture(0, source.texture);
    device->SetPixelShader(pixel_shaders[pass]);
    float constants[2][4] = {
        { 1.0f / source.width, 1.0f / source.height, (float)destination.width, (float)destination.height },
        { direction_x / source.width, direction_y / source.height, 0, 0 },
    };
    device->SetPixelShaderConstantF(0, constants[0], 2);
    // Direct3D 9 pixel centers are at whole coordinates: shift by half a pixel
    float x = 1.0f / destination.width, y = 1.0f / destination.height;
    const float quad[4][6] = {
        { -1 - x,  1 + y, 0, 1, 0, 0 }, { 1 - x,  1 + y, 0, 1, 1, 0 },
        { -1 - x, -1 + y, 0, 1, 0, 1 }, { 1 - x, -1 + y, 0, 1, 1, 1 },
    };
    device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof quad[0]);
}

// Constants of the look of the place and of the light shafts
void SceneEffect::set_place(bool use_depth) {
    const GameScene& place = read_game_scene(camera);
    float parts[(PLACE_COUNT + 3) / 4][4] = {};
    memcpy(parts, place.places, sizeof place.places);
    device->SetVertexShaderConstantF(0, parts[0], ARRAYSIZE(parts));

    float point[3], away = 0;
    if (!place.has_ground || !camera.ground_at(0, 0, GROUND_HEIGHT, point, away)) away = 0;
    float brightest = max(place.sun_color[0], max(place.sun_color[1], max(place.sun_color[2], 0.001f)));
    bool sun = use_depth && place.has_sun && away > 0 && place.sunlight[2] < -0.2f;

    // The light shafts keep the side of the sun, but lean mostly across the view
    float side = max(hypotf(camera.right[0], camera.right[1]), 0.001f);
    float slope = max(hypotf(place.sunlight[0], place.sunlight[1]), 0.001f);
    const float side_x = camera.right[0] / side, side_y = camera.right[1] / side;
    const float across = (place.sunlight[0] * side_x + place.sunlight[1] * side_y) / slope * min(slope, 0.5f) * 1.4f;
    const float along = (place.sunlight[1] * side_x - place.sunlight[0] * side_y) / slope * min(slope, 0.5f) * 0.4f;
    const float shaft_x = side_x * across - side_y * along, shaft_y = side_y * across + side_x * along;

    const float *position = camera.position, *right = camera.right, *up = camera.up, *forward = camera.forward;
    const float down = max(-place.sunlight[2], 0.4f);           // the shadows of the clouds fall along the true sun
    float constants[7][4] = {
        { position[0], position[1], position[2], away },
        { right[0], right[1], right[2], GROUND_HEIGHT },
        { up[0], up[1], up[2], (GetTickCount() % 3600000) / 1000.0f },
        { forward[0], forward[1], forward[2], place.is_town ? 1.0f : 0.0f },
        { shaft_x, shaft_y, -1.0f, sun ? 1.0f : 0.0f },
        { place.sun_color[0] / brightest, place.sun_color[1] / brightest, place.sun_color[2] / brightest, min(brightest * 2.0f, 1.0f) },
        { place.sunlight[0] / down, place.sunlight[1] / down, use_depth && place.weather && away > 0 ? 1.0f : 0.0f, use_depth && place.has_sun ? place.clouds : 0.0f },
    };
    device->SetPixelShaderConstantF(6, constants[0], ARRAYSIZE(constants));
}

bool SceneEffect::apply(IDirect3DTexture9* image, IDirect3DTexture9* effects) {
    if (!enabled || targets_failed) return false;
    if (!vertex_shader && (shaders_tried || !load_shaders())) return false;
    bool drawn = false;

    IDirect3DSurface9 *screen = nullptr, *render_target = nullptr, *depth = nullptr;
    device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &screen);
    device->GetRenderTarget(0, &render_target);
    if (screen && screen == render_target) {
        D3DSURFACE_DESC desc;
        screen->GetDesc(&desc);
        bool ready = scene.texture && desc.Width == screen_desc.Width && desc.Height == screen_desc.Height
                  && desc.Format == screen_desc.Format && desc.MultiSampleType == screen_desc.MultiSampleType;
        if ((ready || create_targets(desc)) && SUCCEEDED(saved_state->Capture())) {
            HRESULT copied = image ? D3D_OK : device->StretchRect(screen, nullptr, scene.surface, nullptr, D3DTEXF_NONE);
            if (SUCCEEDED(copied)) {
                device->GetDepthStencilSurface(&depth);
                device->SetDepthStencilSurface(nullptr);
                set_states();
                for (DWORD sampler = 1; sampler < 10; sampler++) device->SetTexture(sampler, nullptr);

                // the depth buffer still holds the scene, when the game drew it with the one we gave
                bool use_depth = has_camera && depth_buffer.surface && depth == depth_buffer.surface;
                float constants[4][4] = {
                    { projection[0], projection[1], projection[2], projection[3] },
                    { center[0], center[1], use_depth ? 1.0f : 0.0f, image && effects ? 1.0f : 0.0f },
                    { fog[0], fog[1], fog[2], fog[3] }, { fog[4], fog[5], fog[6], fog[7] },
                };
                device->SetPixelShaderConstantF(2, constants[0], 4);
                set_place(use_depth);
                if (use_depth) {
                    device->SetTexture(3, depth_buffer.texture);
                    draw(PASS_OCCLUSION, occlusion, scene);
                    device->SetTexture(4, occlusion.texture);
                    device->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);        // four values, alpha included
                    draw(PASS_SHAFT_CELLS, shaft_cells, scene);
                    device->SetRenderState(D3DRS_COLORWRITEENABLE, 0x7);
                    device->SetTexture(6, shaft_cells.texture);
                    draw(PASS_CLOUD_CELLS, cloud_cells, scene);
                    device->SetTexture(8, cloud_cells.texture);
                    draw(PASS_SHAFTS, half_size, scene);
                    device->SetTexture(4, half_size.texture);
                    draw(PASS_HALF_SIZE_BLUR, half_temp, half_size, 1, 0);
                    device->SetTexture(4, half_temp.texture);
                    draw(PASS_HALF_SIZE_BLUR, half_size, half_temp, 0, 1);
                    device->SetTexture(4, half_size.texture);
                }
                if (image) {
                    Target full_range;
                    full_range.texture = image;
                    full_range.width = desc.Width;
                    full_range.height = desc.Height;
                    if (effects) {
                        // the light of fire and spells on what is around
                        Target light = full_range;
                        light.texture = effects;
                        draw(PASS_DOWNSAMPLE, near_temp, light);
                        draw(PASS_DOWNSAMPLE, wide_bloom, near_temp);
                        draw(PASS_BLUR, wide_temp, wide_bloom, 1, 0);
                        draw(PASS_BLUR, wide_bloom, wide_temp, 0, 1);
                        device->SetTexture(1, effects);
                        device->SetTexture(2, wide_bloom.texture);
                    }
                    draw(PASS_TONE, scene, full_range);
                    device->SetTexture(1, nullptr);
                    device->SetTexture(2, nullptr);
                }
                draw(PASS_BRIGHT, near_bloom, scene);
                draw(PASS_BLUR, near_temp, near_bloom, 1, 0);
                draw(PASS_BLUR, near_bloom, near_temp, 0, 1);
                draw(PASS_DOWNSAMPLE, wide_bloom, near_bloom);
                draw(PASS_BLUR, wide_temp, wide_bloom, 1, 0);
                draw(PASS_BLUR, wide_bloom, wide_temp, 0, 1);

                Target screen_target;
                screen_target.surface = screen;
                screen_target.width = desc.Width;
                screen_target.height = desc.Height;
                device->SetTexture(1, near_bloom.texture);
                device->SetTexture(2, wide_bloom.texture);
                draw(PASS_AVERAGE, average, wide_bloom);
                device->SetTexture(5, average.texture);
                device->SetTexture(7, image);                   // its alpha: the screen has none
                device->SetTexture(9, effects);                 // light of the fire and spells
                draw(PASS_COMPOSITE, graded, scene);
                draw(PASS_SMOOTH, screen_target, graded);

                device->SetDepthStencilSurface(depth);
                drawn = true;
            }
            saved_state->Apply();
            if (first_apply) shader_log(SUCCEEDED(copied) ? has_camera && depth_buffer.surface && depth == depth_buffer.surface
                                            ? "first frame drawn, with depth" : "first frame drawn, without depth" : "could not copy the screen (0x%08X)", copied);
            first_apply = false;
        }
    }
    release(depth);
    release(render_target);
    release(screen);
    return drawn;
}

void SceneEffect::on_frame_end() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    bool down = process == GetCurrentProcessId() && (GetAsyncKeyState(TOGGLE_KEY) & 0x8000);
    if (down && !key_was_down) {
        enabled = !enabled;
        shader_log(enabled ? "effect on" : "effect off");
    }
    key_was_down = down;

    DWORD now = GetTickCount();
    if (shaders_tried && now - last_file_check > 1000) {
        last_file_check = now;
        FILETIME time;
        if (shader_file_time(time) && CompareFileTime(&time, &file_time) != 0) load_shaders();
    }
}
