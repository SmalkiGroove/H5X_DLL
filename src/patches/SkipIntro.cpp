#include "pch.h"
#include <cstring>

// Skip the logo videos played before the main menu.
//
// The "mainmenu" command (profiles\start.cfg) plays the "intro" movie list of UIGameRoot
// (video/intro_a1.xml) before opening the menu, unless its argument is non zero.
// The jne to the no-intro path is made unconditional. The outro is not affected.
//
// Applied from DllMain, not from the patch list: the list is only applied at the first
// TrackingCount call, which may come after the startup commands.

static const int SkipIntro_site = 0x0069385E;  // cmp edi, ebx / jne +0x47 / push "intro" end
static const unsigned char SkipIntro_expected[] = { 0x3B, 0xFB, 0x75, 0x47, 0x68, 0x0D, 0x18, 0xE3, 0x00 };
static const int SkipIntro_jump_offset = 2;
static bool SkipIntro_applied = false;

// Called under the loader lock, before the log is opened: Win32 memory calls only.
void SkipIntro_apply() {
    unsigned char* site = (unsigned char*)SkipIntro_site;
    DWORD protection;
    if (!VirtualProtect(site, sizeof(SkipIntro_expected), PAGE_EXECUTE_READWRITE, &protection)) return;

    // another executable loading the DLL does not have these bytes here
    if (memcmp(site, SkipIntro_expected, sizeof(SkipIntro_expected)) == 0) {
        site[SkipIntro_jump_offset] = 0xEB;    // jmp short
        SkipIntro_applied = true;
    }
    VirtualProtect(site, sizeof(SkipIntro_expected), protection, &protection);
}

void SkipIntro_init(pugi::xml_document& doc) {
    writeLog(INFO, SkipIntro_applied ? "SkipIntro: intro videos disabled" : "SkipIntro: patch site not found, intro videos kept");
}
