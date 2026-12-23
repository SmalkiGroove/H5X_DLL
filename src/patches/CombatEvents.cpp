#include "pch.h"
#include "CombatRoutines.h"
#include "LuaScript.h"
#include <vector>

// The moments of a combat the native routines act at (CombatRoutines.h). All are inside the engine's combat
// simulation (NWorld::CCombat), which every machine executes, so the routines change the battle directly and the
// machines stay in step.
// - Combat start: the world's turn advance FUN_00AF5930 has just run the game's own start effects (FUN_00AF2310), once
//   per combat, after the tactics phase.
// - Between two actions: the start of the same function, run once the previous action is over and before the end of
//   combat is tested. The deaths of that action are handled here, after what the action itself changes.
// - Turn start: the same function picks the unit that gets control (FUN_00AF26F0).
// - Death: the death method every unit kind shares (0x00A6FA50) only records the unit.
// - Dive: where the Battle Dive ability (executor 0x00984A00) decides between waiting in the air and landing at once.

void CombatStartFork();
void BetweenActionsFork();
void NextUnitFork();
void UnitDeathFork();
void DiveTakeOffFork();

int CombatStart_fork = 0x00AF5A2B;       // lea ecx,[esi+8] / mov byte [esi+0D8h],1 (esi = CCombat, ebp = time)
int CombatStart_return = 0x00AF5A35;
int BetweenActions_fork = 0x00AF5940;    // call FUN_00AF4F40, the end of combat test
int BetweenActions_func = 0x00AF4F40;
int NextUnit_fork = 0x00AF5B0E;          // call FUN_00AF26F0, thiscall(0): the unit that gets control
int UnitDeath_fork = 0x00A6FA50;         // sub esp,18h / push ebx / push ebp / push esi
int UnitDeath_return = 0x00A6FA56;
int DiveTakeOff_fork = 0x00985474;       // cmp edi,esi / je 0098552Dh (ebp = diver)
int DiveTakeOff_return = 0x0098547C;
int DiveTakeOff_stay = 0x0098552D;       // the diver stays in the air
int DiveTakeOff_land = 0x009854C9;       // the diver lands now

void CombatEvents_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, CombatStart_fork, 10, CombatStartFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_CALL, BetweenActions_fork, 5, BetweenActionsFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_CALL, NextUnit_fork, 5, NextUnitFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, UnitDeath_fork, 6, UnitDeathFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, DiveTakeOff_fork, 8, DiveTakeOffFork, 0, 0, 0 });
}

typedef ICombatUnit*(__thiscall* CurrentUnitFn)(ICombat*, int);
static const CurrentUnitFn current_unit = (CurrentUnitFn)0x00AF26F0;

static const int max_turns_skipped = 4;   // units a turn routine can pass the turn over in a row

// State of the current combat
static ICombat* running = nullptr;
static std::map<std::string, int> starting_army[2];   // per side: 0 attacker, 1 defender
static ICombatUnit* turn_handled = nullptr;          // its turn routines ran, until it spends the turn
struct Death {
	ICombat* combat;
	ICombatUnit* unit;
};
static std::vector<Death> deaths;                    // of the action being played

std::map<std::string, int>& combat_starting_army(int side) {
	return starting_army[side];
}

static int __stdcall combat_start(ICombat* combat, int time) {
	running = combat;
	turn_handled = nullptr;
	deaths.clear();
	for (int side = 0; side < 2; side++) {
		starting_army[side].clear();
		if (!combat->army(side)) continue;
		for (ICombatUnit* unit : creature_stacks(combat->army(side))) {
			starting_army[side][unit_name(combat, unit)] = unit->count();
		}
	}
	Battle battle = { combat, time };
	ability_combat_start(battle);
	skill_combat_start(battle);
	haven_combat_start(battle);
	artifact_combat_start(battle);
	skill_summons(battle);
	return battle.time;
}

static int __stdcall between_actions(ICombat* combat, int time) {
	if (combat != running) return time;
	// the unit spent its turn: its next one is a new turn
	ICombatUnit* spent = nullptr;
	if (turn_handled && (engine_object_released((int*)turn_handled) || turn_handled->atb() < 1.0f)) {
		if (!engine_object_released((int*)turn_handled) && !turn_handled->is_dead()) spent = turn_handled;
		turn_handled = nullptr;
	}

	Battle battle = { combat, time };
	std::vector<Death> fallen;
	fallen.swap(deaths);
	for (const Death& death : fallen) {
		if (death.combat != combat || engine_object_released((int*)death.unit) || death.unit->spawn()) continue;
		artifact_death(battle, death.unit);
	}
	artifact_between_actions(battle);
	if (spent) haven_turn_end(battle, spent);
	return battle.time;
}

static void turn_start(Battle& battle, ICombatUnit* unit) {
	ability_turn(battle, unit);
	artifact_turn(battle, unit);
	skill_turn(battle, unit);
	haven_turn(battle, unit);
}

// A turn routine may give the control to another unit (Ballista Commander): that one's turn starts then.
static ICombatUnit* __stdcall next_unit(ICombat* combat, int* time) {
	ICombatUnit* unit = current_unit(combat, 0);
	if (combat != running) return unit;
	Battle battle = { combat, *time };
	for (int i = 0; i < max_turns_skipped && unit && unit != turn_handled; i++) {
		turn_handled = unit;
		turn_start(battle, unit);
		unit = current_unit(combat, 0);
	}
	*time = battle.time;
	return unit;
}

static void __fastcall unit_death(char* object) {
	// the CombatUnit of the death method's this, as its own code reads it (0x00A6B6B2)
	if (object == (char*)0xB4) return;
	char* base = object - 0xB0;
	ICombatUnit* unit = (ICombatUnit*)(base + (*(int**)base)[2]);
	ICombat* combat = (ICombat*)unit->combat();
	if (combat && combat == running) deaths.push_back({ combat, unit });
}

static int __stdcall dive_take_off(ICombatUnit* diver) {
	ICombat* combat = (ICombat*)diver->combat();
	return combat && combat == running && haven_instant_dive(combat, diver);
}

// esi = CCombat, ebp = time
__declspec(naked) void CombatStartFork() {
	__asm
	{
		push ebp
		push esi
		call combat_start
		mov ebp, eax
		lea ecx, [esi + 8]
		mov byte ptr [esi + 0xD8], 1
		jmp [CombatStart_return]
	}
}

// Called in place of FUN_00AF4F40, which returns straight to the caller. esi = ecx = CCombat, ebp = time
__declspec(naked) void BetweenActionsFork() {
	__asm
	{
		push ecx
		push ebp
		push esi
		call between_actions
		mov ebp, eax
		pop ecx
		jmp [BetweenActions_func]
	}
}

// Called in place of FUN_00AF26F0: ecx = CCombat, [esp+4] = 0, ebp = time
__declspec(naked) void NextUnitFork() {
	__asm
	{
		push ebp
		mov eax, esp
		push eax
		push ecx
		call next_unit
		pop ebp
		ret 4
	}
}

// ecx = the dying unit's death subobject
__declspec(naked) void UnitDeathFork() {
	__asm
	{
		pushad
		call unit_death
		popad
		sub esp, 0x18
		push ebx
		push ebp
		push esi
		jmp [UnitDeath_return]
	}
}

// ebp = the diver's CombatUnit, edi = the unit the game compares it with (none = no landing now)
__declspec(naked) void DiveTakeOffFork() {
	__asm
	{
		pushad
		push ebp
		call dive_take_off
		test eax, eax
		popad
		jnz DIVE_LAND
		cmp edi, esi
		je DIVE_STAY
		jmp [DiveTakeOff_return]
	DIVE_LAND:
		jmp [DiveTakeOff_land]
	DIVE_STAY:
		jmp [DiveTakeOff_stay]
	}
}
