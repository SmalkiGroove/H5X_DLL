#include "pch.h"
#include "events/Dispatch.h"

// The end of combat check of the world (NWorld::CCombat, FUN_00AF4F40), which every machine executes:
// - events::on_combat_end_check runs there. A handler that holds the combat makes it answer "busy" once: the world does
//   not check again while the armies are animating, so the combat ends when what the handler started is over.
// - play_guardian_angel (CombatActions.h): the game's own Guardian Angel effect with a chosen stack.

void FinishCheckFork();
void GuardianAngelTargetFork();

int FinishCheck_fork = 0x00AF4F70;       // mov eax,[esi] / mov ecx,esi / call [eax+0CCh] (esi = CCombat)
int FinishCheck_return = 0x00AF4F7A;     // test al,al: go on when the checks are on
int FinishCheck_hold = 0x00AF5128;       // mov al,1 / pop esi / add esp,0Ch / ret: the combat is busy, no next turn
int GuardianAngelTarget_fork = 0x009889A3;       // FUN_00988860, stack chosen ([esp+28h]): xor edx,edx / mov ecx,28h
int GuardianAngelTarget_return = 0x009889AA;

void FinishCheckHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, FinishCheck_fork, 10, FinishCheckFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, GuardianAngelTarget_fork, 7, GuardianAngelTargetFork, 0, 0, 0 });
}

// The game's Guardian Angel: an Archangel appears, resurrects the stack and disappears. thiscall-like: ecx = the time it
// starts at, edx = the army; returns the time it ends at.
typedef int(__fastcall* GuardianAngelFn)(int time, ICombatArmy* army);
static const GuardianAngelFn guardian_angel_effect = (GuardianAngelFn)0x00988860;

static ICombatUnit* angel_target = nullptr;      // set while the effect runs for a chosen stack, nullptr = its own choice

int play_guardian_angel(ICombatArmy* army, ICombatUnit* target, int time) {
	angel_target = target;
	int end = guardian_angel_effect(time, army);
	angel_target = nullptr;
	return end;
}

// Answers of the hook in the end of combat check. The code at FinishCheck_return reads al as "the checks are on".
enum {
	FINISH_OFF = 0,     // the checks are off: go on with the turns
	FINISH_ON = 1,      // the vanilla check
	FINISH_HOLD = 2     // an effect is at work: nothing else happens
};

static int __fastcall finish_check(ICombat* combat) {
	if (!combat->finish_checks()) return FINISH_OFF;
	Battle battle = { combat, combat->animation_end() };
	return events::fire_combat_end_check(battle) ? FINISH_HOLD : FINISH_ON;
}

// esi = CCombat
__declspec(naked) void FinishCheckFork() {
	__asm
	{
		mov ecx, esi
		call finish_check
		cmp eax, FINISH_HOLD
		je hold
		jmp [FinishCheck_return]      // tests al
	hold:
		jmp [FinishCheck_hold]
	}
}

// FUN_00988860 after its search of a dead stack: [esp+28h] = the stack it resurrects
__declspec(naked) void GuardianAngelTargetFork() {
	__asm
	{
		mov eax, angel_target
		test eax, eax
		je keep
		mov [esp + 0x28], eax
	keep:
		xor edx, edx
		mov ecx, 0x28
		jmp [GuardianAngelTarget_return]
	}
}
