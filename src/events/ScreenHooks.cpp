#include "pch.h"
#include "combat/CombatFeedback.h"

// The arena screen update FUN_0054AD10, after the loop over the new combat events: what the combat effects show on this
// screen is added there (CombatFeedback.cpp).

void ScreenFeedbackFork();
int ScreenFeedback_fork = 0x0054B43E;     // mov edi,[esp+44h] / mov edx,[esp+48h]
int ScreenFeedback_return = 0x0054B446;

void ScreenHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, ScreenFeedback_fork, 8, ScreenFeedbackFork, 0, 0, 0 });
}

// esi = FUN_0054AD10's this, the manager is at esi - 0x564
__declspec(naked) void ScreenFeedbackFork() {
	__asm
	{
		pushad
		lea ecx, [esi - 0x564]
		call combat_screen_update
		popad
		mov edi, dword ptr [esp + 0x44]
		mov edx, dword ptr [esp + 0x48]
		jmp [ScreenFeedback_return]
	}
}
