// Runs the shader DLL on a picture, without the game.
// test_shader <d3d9.dll> <in.bmp> <out.bmp> [antialiasing samples] [place]     (32 bit top-down or bottom-up BMP)
// The place is the line of LOOKS in H5X_Shader.fx, 1 (grass) by default.
// With "scene" as the picture: draws a few boxes on a plain, to check the effects that use the depth.
// Also checks that the device state comes back unchanged and that a Reset works.
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <math.h>

static int failures;
static void check(bool ok, const char* what) { printf("%s: %s\n", ok ? "ok  " : "FAIL", what); failures += !ok; }

struct Vertex { float x, y, z; DWORD color; };
static void quad(std::vector<Vertex>& out, const float (*p)[3], DWORD color) {
    for (int i : { 0, 1, 2, 0, 2, 3 }) out.push_back({ p[i][0], p[i][1], p[i][2], color });
}
static void box(std::vector<Vertex>& out, float x, float y, float size, float height) {
    float a = x - size, b = x + size, c = y - size, d = y + size, h = height;
    const float sides[5][4][3] = { { {a,c,0},{b,c,0},{b,c,h},{a,c,h} }, { {a,d,0},{b,d,0},{b,d,h},{a,d,h} },
        { {a,c,0},{a,d,0},{a,d,h},{a,c,h} }, { {b,c,0},{b,d,0},{b,d,h},{b,c,h} }, { {a,c,h},{b,c,h},{b,d,h},{a,d,h} } };
    const DWORD colors[5] = { 0xFFB0A898, 0xFFB0A898, 0xFF988F80, 0xFF988F80, 0xFFC8C0B0 };
    for (int i = 0; i < 5; i++) quad(out, sides[i], colors[i]);
}

// The camera of the game's menu: 2 to 1500 units, given to the vertex shaders as the game does
static void draw_scene(IDirect3DDevice9* dev, float aspect) {
    std::vector<Vertex> v;
    const float ground[4][3] = { {-400,-400,0}, {400,-400,0}, {400,400,0}, {-400,400,0} };
    quad(v, ground, 0xFF80A060);
    box(v, 0, 10, 4, 10); box(v, 10, 14, 3, 5); box(v, -10, 8, 2, 14); box(v, -5, 60, 12, 30); box(v, 30, 120, 15, 40);
    float zn = 2, zf = 1500, A = zf / (zf - zn), B = -zn * A, py = 2.4f, px = py / aspect;
    float s = sinf(0.45f), c = cosf(0.45f), eye[3] = { 0, -32, 20 };
    float basis[3][3] = { { 1, 0, 0 }, { 0, s, c }, { 0, c, -s } };       // right, up, forward
    float view[3][4], m[4][4];
    for (int i = 0; i < 3; i++) {
        view[i][3] = 0;
        for (int j = 0; j < 3; j++) { view[i][j] = basis[i][j]; view[i][3] -= basis[i][j] * eye[j]; }
    }
    for (int j = 0; j < 4; j++) {
        m[0][j] = px * view[0][j]; m[1][j] = py * view[1][j]; m[3][j] = view[2][j];
        m[2][j] = A * view[2][j] + (j == 3 ? B : 0);
    }
    const float fog[8] = { -0.004f, 1.4f, 0, 1, 0.7f, 0.75f, 0.85f, 1 };
    dev->SetVertexShaderConstantF(10, m[0], 4);
    dev->SetVertexShaderConstantF(19, fog, 2);
    D3DMATRIX all, one = {};
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { all.m[j][i] = m[i][j]; one.m[i][j] = i == j; }
    dev->SetTransform(D3DTS_WORLD, &one); dev->SetTransform(D3DTS_VIEW, &one); dev->SetTransform(D3DTS_PROJECTION, &all);
    dev->SetRenderState(D3DRS_LIGHTING, FALSE); dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_ZENABLE, TRUE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetPixelShader(nullptr); dev->SetVertexShader(nullptr); dev->SetTexture(0, nullptr);
    dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    dev->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFFB0C0D8, 1, 0);
    check(SUCCEEDED(dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)v.size() / 3, v.data(), sizeof(Vertex))), "scene drawn");
}


int main(int argc, char** argv) {
    if (argc < 4) return 2;
    bool scene = !strcmp(argv[2], "scene"), bottom_up = false;
    int w = 1280, h = 720;
    std::vector<DWORD> pixels(w * h);
    if (!scene) {
        FILE* f = fopen(argv[2], "rb");
        if (!f) { printf("no file %s\n", argv[2]); return 2; }
        BITMAPFILEHEADER fh; BITMAPINFOHEADER ih;
        fread(&fh, sizeof fh, 1, f); fread(&ih, sizeof ih, 1, f);
        w = ih.biWidth; h = abs(ih.biHeight);
        bottom_up = ih.biHeight > 0;
        pixels.resize(w * h);
        fseek(f, fh.bfOffBits, SEEK_SET); fread(pixels.data(), 4, w * h, f); fclose(f);
    }
    SetEnvironmentVariableA("H5X_SHADER_TEST", argc > 5 ? argv[5] : "1");

    HMODULE dll = LoadLibraryA(argv[1]);
    auto create = (IDirect3D9 * (WINAPI*)(UINT)) GetProcAddress(dll, "Direct3DCreate9");
    auto apply = (void(__cdecl*)())GetProcAddress(dll, "H5XShader_Apply");
    auto begin = (void(__cdecl*)())GetProcAddress(dll, "H5XShader_Begin");
    HWND window = CreateWindowA("STATIC", "test", WS_POPUP, 0, 0, w, h, 0, 0, 0, 0);
    IDirect3D9* d3d = create(D3D_SDK_VERSION);
    D3DPRESENT_PARAMETERS pp = {};
    pp.BackBufferWidth = w; pp.BackBufferHeight = h; pp.BackBufferFormat = D3DFMT_X8R8G8B8; pp.BackBufferCount = 1;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.Windowed = TRUE; pp.hDeviceWindow = window;
    pp.EnableAutoDepthStencil = TRUE; pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    if (argc > 4) pp.MultiSampleType = (D3DMULTISAMPLE_TYPE)atoi(argv[4]);
    IDirect3DDevice9* dev = nullptr;
    HRESULT hr = d3d->CreateDevice(0, D3DDEVTYPE_HAL, window, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &dev);
    check(SUCCEEDED(hr), "CreateDevice");
    if (!dev) return 1;
    check(dev->GetAvailableTextureMem() <= 0x40000000, "texture memory capped");

    auto frame = [&](bool save) {
        IDirect3DSurface9 *back, *upload, *resolved, *sys, *depth, *rt, *depth_after;
        dev->CreateOffscreenPlainSurface(w, h, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &upload, 0);
        D3DLOCKED_RECT r; upload->LockRect(&r, 0, 0);
        for (int y = 0; y < h; y++) memcpy((char*)r.pBits + y * r.Pitch, &pixels[(bottom_up ? h - 1 - y : y) * w], w * 4);
        upload->UnlockRect();
        dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back);
        dev->GetDepthStencilSurface(&depth);
        dev->BeginScene();
        check(SUCCEEDED(dev->StretchRect(upload, 0, back, 0, D3DTEXF_NONE)), "picture on the back buffer");
        // the scene goes to another image than the back buffer, which the game must not see
        begin();
        dev->GetRenderTarget(0, &rt); check(rt == back, "render target unchanged for the game"); rt->Release();
        check(SUCCEEDED(dev->SetRenderTarget(0, back)), "back buffer set again");
        if (scene) draw_scene(dev, (float)w / h);
        D3DVIEWPORT9 vp = { 10, 20, (DWORD)w / 2, (DWORD)h / 2, 0.1f, 0.9f }, vp2;
        dev->SetViewport(&vp);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE); dev->SetRenderState(D3DRS_ZENABLE, TRUE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW); dev->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
        dev->SetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
        float c[4] = { 1, 2, 3, 4 }, c2[4] = {}; dev->SetPixelShaderConstantF(1, c, 1);
        dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);

        apply();

        DWORD v; dev->GetViewport(&vp2); check(!memcmp(&vp, &vp2, sizeof vp), "viewport restored");
        dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &v); check(v == TRUE, "blending restored");
        dev->GetRenderState(D3DRS_CULLMODE, &v); check(v == D3DCULL_CW, "culling restored");
        dev->GetRenderState(D3DRS_SCISSORTESTENABLE, &v); check(v == TRUE, "scissor restored");
        dev->GetSamplerState(1, D3DSAMP_ADDRESSU, &v); check(v == D3DTADDRESS_MIRROR, "sampler restored");
        dev->GetPixelShaderConstantF(1, c2, 1); check(!memcmp(c, c2, 16), "constants restored");
        dev->GetFVF(&v); check(v == (D3DFVF_XYZ | D3DFVF_DIFFUSE), "vertex format restored");
        IDirect3DPixelShader9* ps; dev->GetPixelShader(&ps); check(!ps, "pixel shader restored");
        IDirect3DBaseTexture9* t; dev->GetTexture(0, &t); check(!t, "texture restored");
        dev->GetRenderTarget(0, &rt); check(rt == back, "render target restored"); rt->Release();
        dev->GetDepthStencilSurface(&depth_after); check(depth_after == depth, "depth buffer restored"); depth_after->Release();
        dev->EndScene();

        dev->CreateRenderTarget(w, h, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &resolved, 0);
        dev->StretchRect(back, 0, resolved, 0, D3DTEXF_NONE);
        dev->CreateOffscreenPlainSurface(w, h, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &sys, 0);
        check(SUCCEEDED(dev->GetRenderTargetData(resolved, sys)), "read back");
        if (save) {
            sys->LockRect(&r, 0, D3DLOCK_READONLY);
            BITMAPFILEHEADER ofh = { 0x4D42, (DWORD)(54 + w * h * 4), 0, 0, 54 };
            BITMAPINFOHEADER oih = { 40, w, -h, 1, 32 };
            FILE* o = fopen(argv[3], "wb"); fwrite(&ofh, 14, 1, o); fwrite(&oih, 40, 1, o);
            for (int y = 0; y < h; y++) fwrite((char*)r.pBits + y * r.Pitch, 4, w, o);
            fclose(o); sys->UnlockRect();
        }
        back->Release(); upload->Release(); resolved->Release(); sys->Release(); depth->Release();
    };
    frame(false);
    check(SUCCEEDED(dev->Reset(&pp)), "Reset");
    frame(true);
    check(dev->Release() == 0, "device released");
    check(d3d->Release() == 0, "Direct3D released");
    printf(failures ? "%d failures\n" : "all passed\n", failures);
    return failures != 0;
}
