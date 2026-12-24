#include "pch.h"
#include "events/Dispatch.h"
#include "combat/CombatActions.h"
#include "patches/LuaScript.h"
#include <map>
#include <vector>

// The moments of a combat the events of Events.h come from. All are inside the engine's combat simulation
// (NWorld::CCombat), which every machine executes, so the effects change the battle directly and the machines stay in
// step.
// - Combat start: the world's turn advance FUN_00AF5930 has just run the game's own start effects (FUN_00AF2310), once
//   per combat, after the tactics phase.
// - Between two actions: the start of the same function, run once the previous action is over and before the end of
//   combat is tested. The deaths of that action are handled here, after what the action itself changes.
// - Turn start: the same function picks the unit that gets control (FUN_00AF26F0).
// - Death: the death method every unit kind shares (0x00A6FA50) only records the unit.
// - Dive: where the Battle Dive ability (executor 0x00984A00) decides between waiting in the air and landing at once.
// - Wait: where a creature takes the Wait order (+0x210, only remembered, for turn_was_wait).
// One more hook serves an action (stands_in_for): where the end of combat writes a side back to its army (ICombatArmy
// +0x54, 0x004DC920), each army stack is matched to the unit that holds it, and the survivors are that unit's.
// Another one for all of them: the creature good morale roll (+0x1CC) fails during an action run out of turn.
// And one for add_stack (stack_appears_at): the add creature command shows the new stack at the combat's clock, which
// is before the animations queued by the simulation; it takes a later time there.

void CombatStartFork();
void BetweenActionsFork();
void NextUnitFork();
void UnitDeathFork();
void DiveTakeOffFork();
void ArmyStackUnitFork();
void CreatureWaitFork();
void GoodMoraleRollFork();
void StackAppearFork();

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
int ArmyStackUnit_fork = 0x004DC9FD;     // call FUN_004D96A0: the unit of an army stack, as the army is written back
int ArmyStackUnit_func = 0x004D96A0;     // thiscall(ICreature*), ret 4
int CreatureWait_fork = 0x008A1990;      // push ebx / mov ebx,[esp+8] / push ebp: the Wait order of a creature
int CreatureWait_return = 0x008A1996;
int GoodMoraleRoll_fork = 0x00A6BA00;    // sub esp,8 / push esi / mov esi,ecx: the good morale roll of a creature
int GoodMoraleRoll_return = 0x00A6BA06;
int StackAppear_fork = 0x004E16F2;       // mov edx,[esi] / mov ecx,esi / mov ebx,eax: eax = the time the stack shows at
int StackAppear_return = 0x004E16F8;

static int appear_time = 0;              // 0 = the game's own

void CombatHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, CombatStart_fork, 10, CombatStartFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_CALL, BetweenActions_fork, 5, BetweenActionsFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_CALL, NextUnit_fork, 5, NextUnitFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, UnitDeath_fork, 6, UnitDeathFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, DiveTakeOff_fork, 8, DiveTakeOffFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_CALL, ArmyStackUnit_fork, 5, ArmyStackUnitFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, CreatureWait_fork, 6, CreatureWaitFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, GoodMoraleRoll_fork, 6, GoodMoraleRollFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, StackAppear_fork, 6, StackAppearFork, 0, 0, 0 });
}

typedef ICombatUnit*(__thiscall* CurrentUnitFn)(ICombat*, int);
static const CurrentUnitFn current_unit = (CurrentUnitFn)0x00AF26F0;

static const int max_turns_skipped = 4;   // units a turn effect can pass the turn over in a row

// State of the current combat
static ICombat* running = nullptr;
static ICombatUnit* turn_handled = nullptr;          // its turn started, until it spends the turn
struct Death {
	ICombat* combat;
	ICombatUnit* unit;
};
static std::vector<Death> deaths;                    // of the action being played
static char* waiting = nullptr;                      // complete object of the creature that took the Wait order

static int __stdcall combat_start(ICombat* combat, int time) {
	running = combat;
	turn_handled = nullptr;
	waiting = nullptr;
	deaths.clear();
	for (int side = 0; side < 2; side++) {
		std::map<std::string, int>& army = combat_starting_army(side);
		army.clear();
		if (!combat->army(side)) continue;
		for (ICombatUnit* unit : creature_stacks(combat->army(side))) army[unit_name(combat, unit)] = unit->count();
	}
	Battle battle = { combat, time };
	events::fire_combat_start(battle);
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
		events::fire_stack_death(battle, death.unit);
	}
	events::fire_between_actions(battle);
	if (spent) events::fire_turn_end(battle, spent);
	waiting = nullptr;
	return battle.time;
}

// A turn effect may give the control to another unit (Ballista Commander): that one's turn starts then.
static ICombatUnit* __stdcall next_unit(ICombat* combat, int* time) {
	ICombatUnit* unit = current_unit(combat, 0);
	if (combat != running) return unit;
	Battle battle = { combat, *time };
	for (int i = 0; i < max_turns_skipped && unit && unit != turn_handled; i++) {
		turn_handled = unit;
		events::fire_turn(battle, unit);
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
	if (!combat || combat != running) return false;
	Battle battle = { combat, combat->animation_end() };
	return events::fire_dive(battle, diver);
}

// `creature` = the this of the Wait method, complete object + 0x148
static void __fastcall creature_waits(char* creature) {
	waiting = creature - CombatCreature_subobject_offset;
}

bool turn_was_wait(ICombatUnit* unit) {
	return waiting && (char*)combat_stack_of(unit) - CombatStack_subobject_offset == waiting;
}

// army stack -> the creature of the unit that stands in for it
static PerCombat<std::map<ICreature*, ICreature*>> stand_ins;

void stands_in_for(ICreature* stand_in, ICreature* replaced) {
	stand_ins.value[replaced] = stand_in;
}

// The creature whose unit counts for the army stack. A combat writes an army back once: forgotten once read, as the
// army stack goes on to the next combats.
static ICreature* __fastcall creature_to_find(ICreature* army_stack) {
	auto found = stand_ins.value.find(army_stack);
	if (found == stand_ins.value.end()) return army_stack;
	ICreature* stand_in = found->second;
	stand_ins.value.erase(found);
	return stand_in;
}

// Called in place of FUN_004D96A0: ecx = the side, [esp+4] = the army stack
__declspec(naked) void ArmyStackUnitFork() {
	__asm
	{
		push ecx
		mov ecx, [esp + 8]
		call creature_to_find
		mov [esp + 8], eax
		pop ecx
		jmp [ArmyStackUnit_func]
	}
}

// ecx = the rolling creature; al = the roll succeeds
__declspec(naked) void GoodMoraleRollFork() {
	__asm
	{
		cmp dword ptr [actions_out_of_turn], 0
		je ROLL_GOOD_MORALE
		xor al, al
		ret

	ROLL_GOOD_MORALE:
		sub esp, 8
		push esi
		mov esi, ecx
		jmp [GoodMoraleRoll_return]
	}
}

// ecx = the waiting creature
__declspec(naked) void CreatureWaitFork() {
	__asm
	{
		pushad
		call creature_waits
		popad
		push ebx
		mov ebx, [esp + 8]
		push ebp
		jmp [CreatureWait_return]
	}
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

void stack_appears_at(int time) {
	appear_time = time;
}

// esi = the combat, eax = its clock
__declspec(naked) void StackAppearFork() {
	__asm
	{
		mov edx, [esi]
		mov ecx, esi
		mov ebx, eax
		cmp dword ptr [appear_time], 0
		je STACK_APPEARS
		mov ebx, dword ptr [appear_time]
	STACK_APPEARS:
		jmp [StackAppear_return]
	}
}
