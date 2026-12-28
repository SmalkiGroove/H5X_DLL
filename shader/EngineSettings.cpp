#include <windows.h>
#include <string.h>
#include "EngineSettings.h"
#include "SceneEffect.h"
#include "Log.h"

// The game keeps its own settings (user_a2.cfg, saved when it exits): its code is pointed to ours instead, so that the
// ones of the player are not changed. A setting at 0 in H5X_Shader.fx leaves the game's.
//   gfx_anisotropic_filter     int   0x00F490B0, capped by the game to what the card can do
//   gfx_depth_tex_resolution   int   0x00F7ACF8, side of the shadow map, set by the display mode function 0x00C6F7B0
// (gfx_lod_switch_distance, float 0x00F49D50, is useless: the same triangles are drawn from 1 to 1000)

static int texture_filter;
static int shadow_size;

static const DWORD FILTER_VARIABLE = 0x00F490B0, SHADOW_VARIABLE = 0x00F7ACF8;
// operands of the instructions using the variable
static const DWORD FILTER_USES[] = { 0x009AE05E, 0x009AE081, 0x009AE0A1, 0x009AE612, 0x009AE62B, 0x009AE689,
                                     0x009D2F5B, 0x009D2F61, 0x009D3331 };
// mov eax, [0x00F7ACF8]
static const DWORD SHADOW_READ = 0x00C6FB5D;        // the setting has just been read, before the limits (0x20 to 0x2000)
static const DWORD SHADOW_FAILED = 0x00C70366;      // the display mode failed: the game halves the setting and tries again

static bool write(DWORD address, const void* bytes, size_t size) {
    DWORD protection;
    if (!VirtualProtect((void*)address, size, PAGE_EXECUTE_READWRITE, &protection)) return false;
    memcpy((void*)address, bytes, size);
    VirtualProtect((void*)address, size, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), (void*)address, size);
    return true;
}

template <size_t N> static bool redirect(const DWORD (&uses)[N], DWORD variable, const void* ours) {
    for (DWORD use : uses) if (*(DWORD*)use != variable) return false;
    DWORD target = (DWORD)ours;
    for (DWORD use : uses) if (!write(use, &target, 4)) return false;
    return true;
}

static bool is_read(DWORD address) { return *(BYTE*)address == 0xA1 && *(DWORD*)(address + 1) == SHADOW_VARIABLE; }

static bool replace_read(DWORD address, void* function) {
    BYTE call[5] = { 0xE8 };
    *(DWORD*)(call + 1) = (DWORD)function - address - 5;
    return write(address, call, sizeof call);
}

static __declspec(naked) void read_shadow_size() {
    __asm {
        mov eax, [shadow_size]
        test eax, eax
        jnz ours
        mov eax, ds:[0x00F7ACF8]
    ours:
        mov ds:[0x00F7ACF8], eax
        ret
    }
}

static __declspec(naked) void shadow_size_failed() {
    __asm {
        mov dword ptr [shadow_size], 0          // from now on the game's own setting, which it lowers
        mov eax, ds:[0x00F7ACF8]
        ret
    }
}

void install_engine_settings() {
    texture_filter = (int)shader_setting("TEXTURE_FILTER");
    shadow_size = (int)shader_setting("SHADOW_SIZE");
    bool ok = true;
    if (texture_filter > 0) ok &= redirect(FILTER_USES, FILTER_VARIABLE, &texture_filter);
    if (shadow_size > 0) {
        ok &= is_read(SHADOW_READ) && is_read(SHADOW_FAILED)
           && replace_read(SHADOW_FAILED, shadow_size_failed) && replace_read(SHADOW_READ, read_shadow_size);
    }
    shader_log("texture filter %d, shadow map %d%s", texture_filter, shadow_size,
               ok ? "" : ": not all applied, unexpected game code");
}
