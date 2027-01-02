#include "pch.h"
#include "events/Dispatch.h"

// Engine hooks of the adventure map events (Events.h). Both run inside the world simulation.
// - New day: CWorld day advance 0x009949D0 (thiscall, no argument): the day counter, the week, then the heroes' own new
//   day of every player. The effects run after it, so the date is the new one.
// - Income: 0x0098EF10 (thiscall world) computes every player's income of the day, by hero and source, into a pending
//   total and the breakdown of the resource tooltip. The day advance (0x00994C5D) then pays the pending total; the map
//   start (0x00998042) only computes it, to show it.
// - Skill applied: 0x00B54770 (thiscall NWorld::CHero(IWorld, skill entry {mastery, skill}, flag)), the game's learn time
//   grants, called for the starting skills (0x00B56F86), a skill learnt or ranked up (0x00B57DB6), Learning at a level up
//   (0x00B57889) and when a hero's skills are applied again (0x00B56DC5, flag 1: no grant, so no effect either).
// - Level up: func_GainLevel 0x00B575D0, reached through the hero vtable (+0x1D0); it returns false without a level.
// - After combat: the world records the result (0x0099F8D0, world vtable +0x1F8), at the end of the combat's end handler
//   0x00AF6680: casualties, experience and loot are applied, and the heroes' previous battle bonuses are already cleared.
//   The computer player's planning fights end the same way and are recorded too. The game rolls the world back after each
//   one (hero army, experience, script variables), so the effects need no filter as long as they only change the world.
// - Step: 0x008DA460 (NWorld::CAdvMapHero vtable +0x20, the hero's object on the map) pays one step of a walk: it writes
//   the movement points left through the hero vtable (+0x100) at 0x008DA56E and returns false when they don't cover the
//   step. esi = the map object, the world at its +0xAC.

typedef void(__thiscall* AdvanceDayFn)(int*);
typedef void(__thiscall* ComputeIncomeFn)(int*);
typedef void(__thiscall* ApplySkillFn)(int*, int*, int*, int);
typedef char(__thiscall* GainLevelFn)(IHero*, int*, int, int, int);
typedef int(__thiscall* AddCombatResultFn)(IWorld*, CombatResult*);

static AdvanceDayFn advance_day = (AdvanceDayFn)0x009949D0;
static ComputeIncomeFn compute_income = (ComputeIncomeFn)0x0098EF10;
static ApplySkillFn apply_skill = (ApplySkillFn)0x00B54770;
static GainLevelFn gain_level = (GainLevelFn)0x00B575D0;
static AddCombatResultFn add_combat_result = (AddCombatResultFn)0x0099F8D0;

static void walk_step_hook();
static void __fastcall advance_day_hook(int* world);
static void __fastcall apply_skill_hook(int* hero_object, int, int* world, int* entry, int flag);
static void __fastcall compute_income_hook(int* world);
static char __fastcall gain_level_hook(IHero* hero, int, int* world, int a2, int skill, int a4);
static int __fastcall record_combat_hook(IWorld* world, int, CombatResult* result);

void AdventureHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_CALL, 0x00998406, 5, advance_day_hook, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_CALL, 0x008DA56E, 6, walk_step_hook, 0, 0, 0 });
	for (int call : { 0x00994C5D, 0x00998042 })
		assembly_patches.push_back({ PATCH_CALL, call, 5, compute_income_hook, 0, 0, 0 });
	for (int call : { 0x00B56DC5, 0x00B56F86, 0x00B57889, 0x00B57DB6 })
		assembly_patches.push_back({ PATCH_CALL, call, 5, apply_skill_hook, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_INT, Hero_vtable_addr + 0x1D0, 4, nullptr, (int)gain_level_hook, 0, 0 });
	assembly_patches.push_back({ PATCH_INT, World_vtable_addr + 0x1F8, 4, nullptr, (int)record_combat_hook, 0, 0 });
	// War Path: the winner's 250 movement points of the end handler (jle -> jmp over them), given by skills/WarPath.cpp
	assembly_patches.push_back({ PATCH_BYTE, 0x00AF383E, 1, nullptr, 0xEB, 0, 0 });
}

static bool is_world(int* world) {
	if (world && *world == World_vtable_addr) return true;
	writeLog(ERRROR, "Adventure: unexpected world object, no adventure effects");
	return false;
}

static void __stdcall spend_move_points(IHero* hero, int* world, int points) {
	hero->set_move_points(points);
	if (!is_world(world)) return;
	MapHero walker = { hero, (IWorld*)world };
	events::fire_step(walker);
}

// Replaces the call of set_move_points: ecx = IHero, [esp+4] = the points left, esi = NWorld::CAdvMapHero
static __declspec(naked) void walk_step_hook() {
	__asm
	{
		push dword ptr [esp + 4]
		push dword ptr [esi + 0ACh]
		push ecx
		call spend_move_points
		ret 4
	}
}

static void __fastcall advance_day_hook(int* world) {
	advance_day(world);
	if (is_world(world)) events::fire_new_day((IWorld*)world);
}

static void __fastcall compute_income_hook(int* world) {
	compute_income(world);
	if (is_world(world)) events::fire_income((IWorld*)world);
}

static int __fastcall record_combat_hook(IWorld* world, int, CombatResult* result) {
	int index = add_combat_result(world, result);
	if (is_world((int*)world)) events::fire_after_combat(world, *result);
	return index;
}

static char __fastcall gain_level_hook(IHero* hero_interface, int, int* world, int a2, int skill, int a4) {
	char gained = gain_level(hero_interface, world, a2, skill, a4);
	if (gained && is_world(world)) {
		MapHero hero = { hero_interface, (IWorld*)world };
		events::fire_level_up(hero);
	}
	return gained;
}

static void __fastcall apply_skill_hook(int* hero_object, int, int* world, int* entry, int flag) {
	apply_skill(hero_object, world, entry, flag);
	if (!is_world(world)) return;
	MapHero hero = { (IHero*)(hero_object + 0x1C / 4), (IWorld*)world };
	if (!flag) events::fire_skill(hero, entry[1], entry[0]);
	// A skill may change the Knowledge: the maximum mana the game keeps follows
	*hero.hero->max_mana_cache() = hero.hero->max_mana(hero.hero->knowledge());
}
