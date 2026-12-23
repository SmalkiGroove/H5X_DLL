#include "pch.h"
#include "events/Dispatch.h"

// Combat start on every creature (neutrals included): events::on_unit_setup

void StartingEffectsFork();

// func_InitCombatEffects (creature combat start, esi = CCombatCreature), after the initial ATB and Agility, on every
// creature (the owner hero test comes after)
int StartingEffects_fork = 0x008AB267;    // mov eax,[esi+4] / mov ecx,[eax+8]
int StartingEffects_return = 0x008AB26D;

void UnitSetupHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, StartingEffects_fork, 6, StartingEffectsFork, 0, 0, 0 });
}

// creature = CCombatCreature (CombatUnit at +4 + [[+4]+8])
static void __fastcall starting_effects(char* creature) {
	events::fire_unit_setup((ICombatUnit*)(creature + 4 + *(int*)(*(int*)(creature + 4) + 8)));
}

__declspec(naked) void StartingEffectsFork() {
	__asm
	{
		mov ecx, esi
		call starting_effects

		mov eax, dword ptr [esi + 0x4]
		mov ecx, dword ptr [eax + 0x8]
		jmp [StartingEffects_return]
	}
}
