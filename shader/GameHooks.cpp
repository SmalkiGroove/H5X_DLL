#include <windows.h>
#include <string.h>
#include "GameHooks.h"
#include "GameScene.h"
#include "Log.h"

// H5X.exe functions (absolute addresses, no ASLR), both __thiscall on the screen (NUI::CBaseScreen):
//   0x0066CA80  draws the 3D scene of the screen
//   0x0066CFE0  draws its interface, bool argument: false draws nothing
// The effect runs at the start of the second one, only when the first one drew something in this frame: a dialog
// shows a copy of the finished screen behind it, which already has the effect.

static int DrawScene_return = 0x0066CA86;
static int DrawInterface_return = 0x0066CFE6;
static const BYTE DrawScene_bytes[] = { 0x81, 0xEC, 0x18, 0x07, 0x00, 0x00, 0x53, 0x55, 0x8B, 0xE9, 0x56, 0x33, 0xF6 };
static const BYTE DrawInterface_bytes[] = { 0x81, 0xEC, 0xF8, 0x06, 0x00, 0x00, 0x53, 0x33, 0xDB, 0x38, 0x9C, 0x24 };

static void (*scene_begins)();
static void (*scene_done)();
static bool scene_drawn;

static void __fastcall before_scene(BYTE* screen) {
    int* scenes = *(int**)(screen + 0x94);
    int current = *(int*)(screen + 0xB4);                   // scene index, 0x2C bytes each
    bool has_scene = scenes && *(int*)((BYTE*)scenes + current * 0x2C) != 0;
    bool replaced = *(int*)(screen + 0xC0) == 2 && *(int*)(screen + 0xBC) != 0;
    bool hidden = *(screen + 0xE9) != 0;
    if (!has_scene || (!replaced && hidden)) return;
    scene_drawn = true;
    set_drawn_screen(screen);
    scene_begins();
}

static void __fastcall before_interface(bool draw) {
    if (!draw || !scene_drawn) return;
    scene_drawn = false;
    scene_done();
}

void game_frame_end() { scene_drawn = false; }

static __declspec(naked) void DrawSceneFork() {
    __asm {
        pushad
        call before_scene           // ecx = screen
        popad
        sub esp, 0x718
        jmp [DrawScene_return]
    }
}

static __declspec(naked) void DrawInterfaceFork() {
    __asm {
        pushad
        movzx ecx, byte ptr [esp + 0x24]   // the argument, above the 8 registers and the return address
        call before_interface
        popad
        sub esp, 0x6F8
        jmp [DrawInterface_return]
    }
}

static bool matches(DWORD address, const BYTE* bytes, size_t size) {
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery((void*)address, &info, sizeof info) || info.State != MEM_COMMIT) return false;
    if (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    if (address + size > (DWORD)info.BaseAddress + info.RegionSize) return false;
    return memcmp((void*)address, bytes, size) == 0;
}

// Replaces the 6 bytes of the `sub esp` that starts the function with a jump
static bool hook(DWORD address, void* target) {
    DWORD protection;
    if (!VirtualProtect((void*)address, 6, PAGE_EXECUTE_READWRITE, &protection)) return false;
    *(BYTE*)address = 0xE9;
    *(DWORD*)(address + 1) = (DWORD)target - address - 5;
    *(BYTE*)(address + 5) = 0x90;
    VirtualProtect((void*)address, 6, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), (void*)address, 6);
    return true;
}

bool install_game_hooks(void (*on_scene_begin)(), void (*on_scene_done)()) {
    if (!matches(0x0066CA80, DrawScene_bytes, sizeof DrawScene_bytes)
        || !matches(0x0066CFE0, DrawInterface_bytes, sizeof DrawInterface_bytes)) return false;
    scene_begins = on_scene_begin;
    scene_done = on_scene_done;
    return hook(0x0066CA80, DrawSceneFork) && hook(0x0066CFE0, DrawInterfaceFork);
}
