#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "ArtifactRoutines.h"
#include "CombatCommands.h"
#include "LuaScript.h"
#include "SkillRoutines.h"
#include <map>
#include <vector>

// SKILL ROUTINES (ported from the combat Lua, skills-routines-combat.lua)
//
// At the combat start:
// (249) Shatter Magic: the enemy hero and enemy creature casters lose 10% of their maximum mana per mastery. Marder
// (Mindreaver) takes twice as much from the enemy hero.
// (185) Houndmasters: a stack of 10 + 2 * hero level + (1 to hero level) Wolves joins for the combat. Arniel (Wolf Tamer)
// gets two of them, a Hound Master gets Hell Hounds with one more per hero level.
// (84) Elemental Balance: for each enemy elemental stack (orb summons included), a stack of the opposite element and of
// the same size joins for the combat. The Summon Elementals spell is handled by the game.
// (21) Rush: a random creature stack of the hero acts next.
// At the start of the hero's turn:
// (113) Imbue Ballista: the hero's ballista acts next.
// At the end of the combat:
// (78) Guardian Angel: when the enemy has no unit left, an Archangel appears, resurrects the stack of the starting army
// with the most valuable losses (creatures lost * 2 ^ tier), and disappears. The defeat case is handled by the game, and
// the victory reuses its effect (FUN_00988860), with the stack chosen here: the game's own choice only takes dead stacks.
//
// A hook in the end of combat check (FUN_00AF4F40) starts the effect on every machine and answers "busy" once. The world
// does not check again while the armies are animating, so the combat ends when the Angel is done.

void FinishCheckFork();
void GuardianAngelTargetFork();

int FinishCheck_fork = 0x00AF4F70;       // mov eax,[esi] / mov ecx,esi / call [eax+0CCh] (esi = CCombat)
int FinishCheck_return = 0x00AF4F7A;     // test al,al: go on when the checks are on
int FinishCheck_hold = 0x00AF5128;       // mov al,1 / pop esi / add esp,0Ch / ret: the combat is busy, no next turn
int GuardianAngelTarget_fork = 0x009889A3;       // FUN_00988860, stack chosen ([esp+28h]): xor edx,edx / mov ecx,28h
int GuardianAngelTarget_return = 0x009889AA;

void SkillRoutines_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, FinishCheck_fork, 10, FinishCheckFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, GuardianAngelTarget_fork, 7, GuardianAngelTargetFork, 0, 0, 0 });
}

static const float rush_atb = 0.999f;
static const float imbue_ballista_atb = 0.999f;
static const int shatter_percent_per_mastery = 10;
static const int houndmasters_base = 10;
static const int houndmasters_per_level = 2;
static const int houndmasters_offset = 1;     // column from the hero's end of the battlefield
static const int elemental_offset = 0;

// The game's Guardian Angel: an Archangel appears, resurrects the stack and disappears. thiscall-like: ecx = the time it
// starts at, edx = the army; returns the time it ends at.
typedef int(__fastcall* GuardianAngelFn)(int time, ICombatArmy* army);
static const GuardianAngelFn guardian_angel_effect = (GuardianAngelFn)0x00988860;
// The test of that effect for a dead stack (ecx = CCombat, edx = unit): it can come back where it lies
typedef char(__fastcall* CanResurrectDeadFn)(ICombat* combat, ICombatUnit* unit);
static const CanResurrectDeadFn can_resurrect_dead = (CanResurrectDeadFn)0x00977DA0;

static ICombatUnit* angel_target = nullptr;      // set while the effect runs for a victory, nullptr = its own choice
static IArena* log_arena = nullptr;              // of the current combat, for the line of the Angel

enum {
	CREATURE_HELL_HOUND = 19,
	CREATURE_FIRE_ELEMENTAL = 85,
	CREATURE_WATER_ELEMENTAL = 86,
	CREATURE_EARTH_ELEMENTAL = 87,
	CREATURE_AIR_ELEMENTAL = 88,
	CREATURE_WOLF = 113,
};

static int creature_type(ICombatUnit* unit) {
	return ((ICombatStack*)unit->combat_stack())->creature()->type_id;
}

// The living creature stacks of the side
static std::vector<ICombatUnit*> creature_stacks(ICombatArmy* army) {
	std::vector<ICombatUnit*> stacks;
	SideUnits units(army);
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (unit && is_creature(unit) && !unit->is_dead()) stacks.push_back(unit);
	}
	return stacks;
}

static void burn_mana(IArena* arena, ICombatUnit* source, ICombatUnit* target, int burn, int mastery) {
	int mana = target->current_mana();
	if (burn > mana) burn = mana;
	if (burn <= 0) return;
	writeLog(INFO, "SkillRoutines: Shatter Magic, mana " + std::to_string(mana) + " -> " + std::to_string(mana - burn));
	set_mana(arena, target, mana - burn);
	queue_trigger_visual(arena, target, shatter_magic_visual[mastery - 1]);
	queue_log_line(arena, shatter_magic_log[mastery - 1], source, target, burn);
}

static void shatter_magic(IArena* arena, ICombat* combat, int side, IHero* hero, ICombatUnit* hero_unit) {
	int mastery = hero->skill_mastery(SKILL_SHATTER_MAGIC);
	ICombatArmy* enemy = combat->army(1 - side);
	if (mastery < 1 || !enemy) return;
	if (mastery > 3) mastery = 3;
	int percent = shatter_percent_per_mastery * mastery;

	ICombatUnit* enemy_hero = side_hero_unit(enemy);
	if (enemy_hero) {
		int burn = (enemy_hero->max_mana() * percent + 50) / 100;
		if (is_hero_named(hero, "Marder")) burn *= 2;
		burn_mana(arena, hero_unit, enemy_hero, burn, mastery);
	}
	for (ICombatUnit* unit : creature_stacks(enemy)) {
		burn_mana(arena, hero_unit, unit, (unit->max_mana() * percent + 50) / 100, mastery);
	}
}

// A stack that is gone after the combat, with its log line when it arrives
static void summon(IArena* arena, int side, ICombatArmy* army, int type, int amount, int offset,
	const TriggerVisual& visual, const TriggerLog& log, ICombatUnit* hero_unit) {
	watch_new_stack(arena, army, type, &visual, &log, hero_unit);
	add_stack(arena, army, side, type, amount, offset, true);
}

static void houndmasters(IArena* arena, ICombat* combat, int side, IHero* hero, ICombatUnit* hero_unit) {
	int level = hero->level();
	if (hero->skill_mastery(PERK_HOUNDMASTERS) < 1 || level < 1) return;
	int amount = houndmasters_base + houndmasters_per_level * level
		+ (int)combat_script_random((int*)combat, level) + 1;
	int type = CREATURE_WOLF;
	if (hero->has_spec(HERO_SPEC_HOUNDS)) {
		type = CREATURE_HELL_HOUND;
		amount += level;
	}
	int stacks = is_hero_named(hero, "Arniel") ? 2 : 1;
	for (int i = 0; i < stacks; i++) {
		summon(arena, side, combat->army(side), type, amount, houndmasters_offset, houndmasters_visual,
			houndmasters_log, hero_unit);
	}
}

static int opposite_elemental(int type) {
	switch (type) {
	case CREATURE_AIR_ELEMENTAL: return CREATURE_EARTH_ELEMENTAL;
	case CREATURE_EARTH_ELEMENTAL: return CREATURE_AIR_ELEMENTAL;
	case CREATURE_FIRE_ELEMENTAL: return CREATURE_WATER_ELEMENTAL;
	case CREATURE_WATER_ELEMENTAL: return CREATURE_FIRE_ELEMENTAL;
	default: return 0;
	}
}

static void elemental_balance(IArena* arena, ICombat* combat, int side, IHero* hero, ICombatUnit* hero_unit) {
	ICombatArmy* enemy = combat->army(1 - side);
	if (hero->skill_mastery(PERK_ELEMENTAL_BALANCE) < 1 || !enemy) return;
	// the enemy stacks there now, and those of the enemy's orbs, which appear later
	std::vector<OrbSummon> elementals = orb_summons(enemy);
	for (ICombatUnit* unit : creature_stacks(enemy)) elementals.push_back({ creature_type(unit), unit->count() });
	for (const OrbSummon& elemental : elementals) {
		int type = opposite_elemental(elemental.type);
		if (!type) continue;
		summon(arena, side, combat->army(side), type, elemental.count, elemental_offset, elemental_balance_visual,
			elemental_balance_log, hero_unit);
	}
}

static void rush(IArena* arena, ICombat* combat, int side, IHero* hero, ICombatUnit* hero_unit) {
	if (hero->skill_mastery(PERK_RUSH) < 1) return;
	std::vector<ICombatUnit*> stacks = creature_stacks(combat->army(side));
	if (stacks.empty()) return;
	ICombatUnit* unit = stacks[combat_script_random((int*)combat, (unsigned int)stacks.size())];
	writeLog(INFO, "SkillRoutines: Rush on " + unit_name(combat, unit));
	post_set_atb(arena, unit, rush_atb);
	queue_trigger_visual(arena, unit, rush_visual);
	queue_log_line(arena, rush_log, hero_unit, unit);
}

void skill_routines_arena(IArena* arena) {
	log_arena = arena;
}

void skill_combat_start(IArena* arena, ICombat* combat, int side) {
	ICombatArmy* army = combat->army(side);
	if (!army) return;
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (!hero || !hero_unit) return;
	shatter_magic(arena, combat, side, hero, hero_unit);
	houndmasters(arena, combat, side, hero, hero_unit);
	elemental_balance(arena, combat, side, hero, hero_unit);
	rush(arena, combat, side, hero, hero_unit);
}

void skill_routines_turn(int* manager, ICombatUnit* unit) {
	if (!unit->hero_interface()) return;
	IHero* hero = owner_hero(unit);
	if (!hero || hero->skill_mastery(PERK_IMBUE_BALLISTA) < 1) return;
	ICombatUnit* ballista = side_ballista(unit->side());
	IArena* arena = combat_arena(manager);
	if (!ballista || ballista->is_dead() || !arena) return;
	post_set_atb(arena, ballista, imbue_ballista_atb);
	queue_trigger_visual(arena, ballista, imbue_ballista_visual);
	write_log_line(arena, imbue_ballista_log, unit);
}

// --- Guardian Angel ---

// Answers of the hook in the end of combat check. The code at FinishCheck_return reads al as "the checks are on".
enum {
	FINISH_OFF = 0,     // the checks are off: go on with the turns
	FINISH_ON = 1,      // the vanilla check
	FINISH_HOLD = 2     // the Angel is at work: nothing else happens
};

// The winning side, when its hero has Guardian Angel and the other side has no unit left; -1 otherwise.
static int angel_side(ICombat* combat) {
	if (!combat->army(0) || !combat->army(1)) return -1;
	bool out[2] = { combat->army(0)->has_no_units(), combat->army(1)->has_no_units() };
	if (out[0] == out[1]) return -1;
	int side = out[0] ? 1 : 0;
	IHero* hero = side_hero(combat->army(side));
	if (!hero || hero->skill_mastery(PERK_GUARDIAN_ANGEL) < 1) return -1;
	// the other side's own Angel is still to come: not a victory yet
	ICombatArmy* enemy = combat->army(1 - side);
	IHero* enemy_hero = side_hero(enemy);
	if (enemy_hero && enemy_hero->skill_mastery(PERK_GUARDIAN_ANGEL) > 0 && !enemy->guardian_angel_used()) return -1;
	return side;
}

// The dead or damaged stack of the starting army of the side with the most valuable losses, nullptr when there is none
static ICombatUnit* most_valuable_loss(ICombat* combat, int side) {
	const std::map<std::string, int>& starting = combat_starting_army(side);
	ICombatUnit* best = nullptr;
	int best_value = 0;
	SideUnits units(combat->army(side));
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (!unit || !is_creature(unit)) continue;
		auto entry = starting.find(unit_name(combat, unit));
		if (entry == starting.end()) continue;         // summoned
		int lost = entry->second - (unit->is_dead() ? 0 : unit->count());
		if (lost <= 0 || (unit->is_dead() && !can_resurrect_dead(combat, unit))) continue;
		int value = lost << ((ICombatStack*)unit->combat_stack())->tier();
		if (value > best_value) {
			best = unit;
			best_value = value;
		}
	}
	return best;
}

// Runs on every machine, from the world's update, when a combat could end.
static int __fastcall finish_check(ICombat* combat) {
	if (!combat->finish_checks()) return FINISH_OFF;
	int side = angel_side(combat);
	if (side < 0) return FINISH_ON;
	ICombatArmy* army = combat->army(side);
	if (army->guardian_angel_used()) return FINISH_ON;   // once per combat, as in a defeat
	ICombatUnit* target = most_valuable_loss(combat, side);
	army->set_guardian_angel_used();
	if (!target) {
		writeLog(INFO, "SkillRoutines: Guardian Angel, no losses to resurrect");
		return FINISH_ON;
	}
	std::string name = unit_name(combat, target);
	int before = target->is_dead() ? 0 : target->count();
	// written first: the screen adds the line of the resurrection when it plays it
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (log_arena && hero_unit) write_log_line(log_arena, guardian_angel_log, hero_unit, target);
	angel_target = target;
	guardian_angel_effect(combat->animation_end(), army);
	angel_target = nullptr;
	writeLog(INFO, "SkillRoutines: Guardian Angel on " + name + ", " + std::to_string(before) + " -> "
		+ std::to_string(target->is_dead() ? 0 : target->count()) + " creatures");
	return FINISH_HOLD;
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
