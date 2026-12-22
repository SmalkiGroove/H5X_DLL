#include "pch.h"
#include "types/Artifacts.h"
#include "types/HeroClasses.h"
#include "types/Spells.h"
#include "AbilityRoutines.h"
#include "ArtifactRoutines.h"
#include "CombatCommands.h"
#include "LuaScript.h"
#include <map>
#include <set>
#include <vector>

// ARTIFACT ROUTINES (ported from the combat Lua, artifacts-routines-combat.lua)
//
// At the combat start:
// (192-195) Orbs of Air / Earth / Fire / Water: summon 10 + 20% of the hero's maximum mana elementals of the kind
// Necropolis set (14), 4 pieces: summon hero level Bone Dragons (Spectral Dragons for a Necropolis hero)
// Bestial set (29), 4 pieces: summon (((10 - tier) ^ 3 + tier) / 2) of a random beast
// Dragon set (19), 6 pieces: the dragon below; 8 pieces: it comes with 100% ATB
// At the start of the hero's turn:
// (80) Beginner Magic Stick: +2 mana
// (82) Runic War Harness: +5% of the maximum mana
// Haven set (11), 4 pieces, Haven hero, at the turn of one of their Angels, Archangels or Seraphs: it casts Encourage on
// a random other creature stack of its side, then gets its ATB back to the maximum (the turn is not lost)
// At the first turn after it appears (any unit but that hero):
// (144) Sentinel's Blade: a Blade Barrier of the hero's side makes the enemy creature stacks next to it attack it.
// (Equipping the Blade also teaches the spell: artifact_teach_spells.)
// When a unit dies:
// (81) Runic War Axe: enemy unit: +25% of the missing mana
// Genji set (22), 4 pieces: enemy unit: +10 + hero level mana (may exceed the maximum; the adventure map Lua turns the
// excess into experience after the battle) and the hero's ATB to 1.0 (acts next)
// War set (24), 4 pieces: enemy unit: the hero's creature stacks of tier 1 to 3 get ATB 0.999
// (183) Moon Charm: the first stack of the hero's starting army to die comes back with its starting size
// Dragon set, 4 pieces: any creature stack dies (either side): the dragon below
// The dragon (once per side and combat, at half ATB below 8 pieces): one Legendary Dragon. Raelag instead gets a
// permanent dungeon dragon: one more creature in their dragon stack, which acts next, or a new stack of one Deep Dragon.
// The set follows its in-game descriptions (and Raelag's specialization), not the older Lua script.
// The combat start comes from a hook in func_CombatStart (0x0056FC5D, right after it launches the Lua DoStart), which
// also records the starting armies; the turn from the hook of AbilityRoutines.cpp; the deaths from a hook at the start of func_CombatDeath
// (0x0056FA90, the engine call behind the Lua UnitDeath, run by the combat display for each death). As the Lua script,
// the routines run on the machine that loaded the combat script and change the battle through posted commands.
// What each trigger shows (sign, spell visual, animation, named effect) and its combat log line are its own entries in
// CombatVisuals.h.
// A destroyed spawned object (blade barrier) is not a stack: it triggers none of the death routines.

void CombatStartFork();
void CombatDeathFork();

int CombatStart_fork = 0x0056FC5D;     // func_CombatStart, after DoStart() is launched: push 2000h (esi = manager)
int CombatStart_return = 0x0056FC62;

int CombatDeath_fork = 0x0056FA90;     // func_CombatDeath: sub esp,0Ch / push esi / push edi (ecx = manager, [esp+4] = unit)
int CombatDeath_return = 0x0056FA95;

void ArtifactRoutines_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, CombatStart_fork, 5, CombatStartFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, CombatDeath_fork, 5, CombatDeathFork, 0, 0, 0 });
}

static const int magic_stick_mana = 2;
static const int harness_mana_divisor = 20;       // 5% of the maximum
static const int war_axe_mana_divisor = 4;        // 25% of the missing mana
static const int genji4_base_mana = 10;       // plus the hero level
static const float genji4_atb = 1.0f;
static const float war4_atb = 0.999f;
static const int war4_max_tier = 3;
static const float atb_next = 0.999f;
static const float atb_half = 0.5f;
static const float atb_full = 1.0f;
static const float atb_again = 2.0f;              // capped at 1.25 by the engine

enum {
	CREATURE_ANGEL = 13,
	CREATURE_ARCHANGEL = 14,
	CREATURE_SERAPH = 112,
	CREATURE_BONE_DRAGON = 41,
	CREATURE_SPECTRAL_DRAGON = 158,    // CREATURE_HORROR_DRAGON
	CREATURE_DEEP_DRAGON = 83,
	CREATURE_BLACK_DRAGON = 84,
	CREATURE_FIRE_ELEMENTAL = 85,
	CREATURE_WATER_ELEMENTAL = 86,
	CREATURE_EARTH_ELEMENTAL = 87,
	CREATURE_AIR_ELEMENTAL = 88,
	CREATURE_RED_DRAGON = 144,
	CREATURE_LEGENDARY_DRAGON = 189,
};

// Griffin, Unicorn, Wyvern, Hydra, Nightmare, Wolf, Manticore, Arcane Eagle, Cave Spider, Basilisk
static const int beasts[] = { 7, 51, 127, 79, 23, 113, 115, 114, 185, 182 };

// Summon columns: the offset from the hero's end of the battlefield (the Lua SummonCreatureSideOffset)
static const int first_column = 2;
static const int last_column = 15;
static const int dragon_column_offset = 3;
static const int beast_column_offset = 4;

struct Orb {
	int artifact;
	int elemental;
	const TriggerVisual* visual;
	const TriggerLog* log;
};
static const Orb orbs[] = {
	{ ARTIFACT_ORB_OF_AIR, CREATURE_AIR_ELEMENTAL, &orb_of_air_visual, &orb_of_air_log },
	{ ARTIFACT_ORB_OF_EARTH, CREATURE_EARTH_ELEMENTAL, &orb_of_earth_visual, &orb_of_earth_log },
	{ ARTIFACT_ORB_OF_FIRE, CREATURE_FIRE_ELEMENTAL, &orb_of_fire_visual, &orb_of_fire_log },
	{ ARTIFACT_ORB_OF_WATER, CREATURE_WATER_ELEMENTAL, &orb_of_water_visual, &orb_of_water_log },
};

// State of the current combat, per side (0 attacker, 1 defender)
static std::map<std::string, int> starting_army[2];   // script name -> creatures at the combat start
static bool moon_charm_used[2];
static bool dragon_summoned[2];
static int summon_count;
static std::set<std::string> seen_spawns;             // script names of the spawned objects already handled
static std::map<std::string, int> encourage_time;     // angel script name -> combat time of its last Encourage

// A new stack of the side, in the column `offset` from its end, on any free row; summoned = gone after the combat.
// Returns its script name.
static std::string add_stack(IArena* arena, ICombatArmy* army, int side, int type, int amount, int offset,
	bool summoned) {
	std::string name = "side-" + std::to_string(side) + "_creature-" + std::to_string(type) + "_dll"
		+ std::to_string(++summon_count);
	int x = side == 0 ? first_column + offset : last_column - offset;
	writeLog(INFO, "ArtifactRoutines: " + std::string(summoned ? "summon " : "add ") + std::to_string(amount)
		+ " of creature " + std::to_string(type) + " for side " + std::to_string(side));
	post_add_creature(arena, army, type, amount, x, -1, name, summoned);
	return name;
}

static bool is_hero_named(IHero* hero, const char* name) {
	const char** script_name = hero->script_name();
	return script_name && script_name[0] && std::string(script_name[0], script_name[1]) == name;
}

static void dragon_set(IArena* arena, ICombatArmy* army, int side) {
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (dragon_summoned[side] || !hero || !hero_unit) return;
	dragon_summoned[side] = true;
	queue_trigger_visual(arena, hero_unit, dragon_set_visual);
	bool full_atb = hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 8;
	float atb = full_atb ? atb_full : atb_half;

	bool raelag = is_hero_named(hero, "Raelag");
	if (raelag) {
		SideUnits units(army);
		for (int i = 0; i < units.size(); i++) {
			ICombatUnit* unit = units[i];
			if (!unit || !is_creature(unit) || unit->is_dead()) continue;
			int type = ((ICombatStack*)unit->combat_stack())->creature()->type_id;
			if (type != CREATURE_DEEP_DRAGON && type != CREATURE_BLACK_DRAGON && type != CREATURE_RED_DRAGON) continue;
			// As the Lua: the stack is replaced by a bigger one under the same name, at the same place
			std::string name = unit_name((ICombat*)unit->combat(), unit);
			int count = unit->count() + 1;
			int position[4] = { 0 };
			unit->position(position);
			queue_log_line(arena, raelag_dragon_log, hero_unit, unit, count);
			post_remove_unit(arena, unit);
			post_add_creature(arena, army, type, count, position[0], position[1], name, false);
			starting_army[side][name] = count;
			set_atb_when_present(arena, name, full_atb ? atb_full : atb_next, count, &raelag_dragon_stack_visual);
			return;
		}
	}
	// Raelag's dragon stays in the army: added, not summoned
	watch_new_stack(arena, army, raelag ? CREATURE_DEEP_DRAGON : CREATURE_LEGENDARY_DRAGON, nullptr, &dragon_set_log,
		hero_unit);
	std::string name = raelag
		? add_stack(arena, army, side, CREATURE_DEEP_DRAGON, 1, dragon_column_offset, false)
		: add_stack(arena, army, side, CREATURE_LEGENDARY_DRAGON, 1, dragon_column_offset, true);
	set_atb_when_present(arena, name, atb, 0, nullptr);
}

static void side_combat_start(IArena* arena, ICombat* combat, int side) {
	ICombatArmy* army = combat->army(side);
	if (!army) return;
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (!hero || !hero_unit) return;

	for (const Orb& orb : orbs) {
		if (!hero->has_artifact(orb.artifact)) continue;
		queue_trigger_visual(arena, hero_unit, *orb.visual);
		watch_new_stack(arena, army, orb.elemental, nullptr, orb.log, hero_unit);
		add_stack(arena, army, side, orb.elemental, 10 + hero_unit->max_mana() / 5, 0, true);
	}
	if (hero->artifact_set_count(ARTIFACT_SET_NECRO) >= 4 && hero->level() > 0) {
		int hero_class = hero->hero_class();
		bool necropolis = hero_class == HERO_CLASS_NECROPOLIS_MIGHT || hero_class == HERO_CLASS_NECROPOLIS_MAGIC;
		queue_trigger_visual(arena, hero_unit, necro_set_visual);
		int dragon = necropolis ? CREATURE_SPECTRAL_DRAGON : CREATURE_BONE_DRAGON;
		watch_new_stack(arena, army, dragon, nullptr, &necro_set_log, hero_unit);
		add_stack(arena, army, side, dragon, hero->level(), 0, true);
	}
	if (hero->artifact_set_count(ARTIFACT_SET_BESTIAL) >= 4) {
		int beast = beasts[combat_script_random((int*)combat, sizeof(beasts) / sizeof(beasts[0]))];
		int tier = get_creature_data(beast)[0x8C / 4];
		int weak = 10 - tier;
		queue_trigger_visual(arena, hero_unit, bestial_set_visual);
		watch_new_stack(arena, army, beast, nullptr, &bestial_set_log, hero_unit);
		add_stack(arena, army, side, beast, (weak * weak * weak + tier) / 2, beast_column_offset, true);
	}
	if (hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 6) dragon_set(arena, army, side);
}

static void __stdcall combat_start(int* manager) {
	for (int side = 0; side < 2; side++) {
		starting_army[side].clear();
		moon_charm_used[side] = false;
		dragon_summoned[side] = false;
	}
	seen_spawns.clear();
	encourage_time.clear();
	if (!combat_has_script(manager)) return;
	IArena* arena = combat_arena(manager);
	if (!arena) return;
	ICombat* combat = arena->combat();
	if (!combat) return;
	// The armies first: the summons below are not part of them
	for (int side = 0; side < 2; side++) {
		SideUnits units(combat->army(side));
		if (!combat->army(side)) continue;
		for (int i = 0; i < units.size(); i++) {
			ICombatUnit* unit = units[i];
			if (unit && is_creature(unit)) starting_army[side][unit_name(combat, unit)] = unit->count();
		}
	}
	ability_routines_log_start(arena, combat);
	for (int side = 0; side < 2; side++) side_combat_start(arena, combat, side);
}

// The routines of the hero of the side that lost the unit.
static void friendly_death(IArena* arena, ICombat* combat, int side, ICombatUnit* unit) {
	ICombatArmy* army = combat->army(side);
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (!hero || !hero_unit || !is_creature(unit)) return;
	std::string name = unit_name(combat, unit);
	auto entry = starting_army[side].find(name);
	if (entry == starting_army[side].end()) return;

	if (!moon_charm_used[side] && hero->has_artifact(ARTIFACT_MOON_CHARM)) {
		moon_charm_used[side] = true;
		int type = ((ICombatStack*)unit->combat_stack())->creature()->type_id;
		int position[4] = { 0 };
		unit->position(position);
		writeLog(INFO, "ArtifactRoutines: Moon Charm revives " + name + ", " + std::to_string(entry->second));
		watch_new_stack(arena, army, type, &moon_charm_visual, &moon_charm_log, hero_unit);
		post_add_creature(arena, army, type, entry->second, position[0], position[1], name, false);
	}
}

// Whether the tiles of two units touch (diagonals included). A size n unit covers x-n+1..x, y-n+1..y.
static bool adjacent(ICombatUnit* a, ICombatUnit* b) {
	int first[4] = { 0 };
	int second[4] = { 0 };
	a->position(first);
	b->position(second);
	int first_size = a->size();
	int second_size = b->size();
	for (int axis = 0; axis < 2; axis++) {
		if (first[axis] - first_size + 1 > second[axis] + 1) return false;
		if (first[axis] + 1 < second[axis] - second_size + 1) return false;
	}
	return true;
}

// Sentinel's Blade: the new Blade Barriers of the side are attacked by the enemy stacks next to them, once per stack.
// turn_unit: nothing happens while it is still the turn of the hero who casts them.
static void sentinel_blade(IArena* arena, ICombat* combat, int side, ICombatUnit* turn_unit) {
	ICombatArmy* army = combat->army(side);
	if (!army) return;
	if (turn_unit->hero_interface() && turn_unit->side() == army) return;
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (!hero || !hero_unit || !hero->has_artifact(ARTIFACT_SENTINELS_BLADE)) return;

	SideUnits units(army);
	std::vector<ICombatUnit*> barriers;
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (!unit || !unit->spawn() || unit->is_dead()) continue;
		std::string name = unit_name(combat, unit);
		if (!seen_spawns.insert(name).second) continue;
		writeLog(INFO, "ArtifactRoutines: new spawned object " + name);
		if (name.find("SPELL_BLADE_BARRIER") != std::string::npos) barriers.push_back(unit);
	}
	if (barriers.empty() || !combat->army(1 - side)) return;

	SideUnits enemies(combat->army(1 - side));
	std::vector<bool> attacked(enemies.size());
	int forced = 0;
	for (ICombatUnit* barrier : barriers) {
		for (int i = 0; i < enemies.size(); i++) {
			if (barrier->is_dead() || engine_object_released((int*)barrier)) break;
			ICombatUnit* enemy = enemies[i];
			if (attacked[i] || !enemy || !is_creature(enemy) || enemy->is_dead() || !adjacent(enemy, barrier)) continue;
			if (!post_forced_attack(arena, enemy, barrier)) continue;
			attacked[i] = true;
			forced++;
			// written now: the screen adds the line of the hit when it reads the attack
			write_log_line(arena, sentinel_blade_log, hero_unit, enemy);
		}
	}
	writeLog(INFO, "ArtifactRoutines: Sentinel's Blade, " + std::to_string(forced) + " forced attacks");
	if (forced > 0) {
		queue_trigger_visual(arena, hero_unit, sentinel_blade_visual);
	}
}

// Haven set: the side's Angel whose turn starts casts Encourage on a random ally, and keeps its turn.
static void angel_encourage(IArena* arena, ICombat* combat, ICombatUnit* unit) {
	int type = ((ICombatStack*)unit->combat_stack())->creature()->type_id;
	if (type != CREATURE_ANGEL && type != CREATURE_ARCHANGEL && type != CREATURE_SERAPH) return;
	ICombatArmy* army = unit->side();
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (!hero || !hero_unit || hero->artifact_set_count(ARTIFACT_SET_HAVEN) < 4) return;
	int hero_class = hero->hero_class();
	if (hero_class != HERO_CLASS_HAVEN_MIGHT && hero_class != HERO_CLASS_HAVEN_MAGIC) return;

	// The turn the cast gives back comes at the same combat time: no second cast then (it would never stop).
	int now = combat->clock()->now();
	std::string name = unit_name(combat, unit);
	auto last = encourage_time.find(name);
	if (last != encourage_time.end() && last->second == now) return;
	encourage_time[name] = now;

	SideUnits units(army);
	std::vector<ICombatUnit*> allies;
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* ally = units[i];
		if (ally && ally != unit && is_creature(ally) && !ally->is_dead()) allies.push_back(ally);
	}
	// In a random order until the engine accepts one (some creatures cannot be encouraged)
	while (!allies.empty()) {
		size_t pick = combat_script_random((int*)combat, (unsigned int)allies.size());
		if (post_unit_cast(arena, unit, SPELL_ENCOURAGE, allies[pick])) {
			writeLog(INFO, "ArtifactRoutines: " + name + " casts Encourage");
			post_set_atb(arena, unit, atb_again);
			queue_trigger_visual(arena, hero_unit, haven_set_visual);
			write_log_line(arena, haven_set_log, unit);
			return;
		}
		allies.erase(allies.begin() + pick);
	}
	writeLog(INFO, "ArtifactRoutines: " + name + " has no ally to encourage");
}

static void hero_turn_mana(IArena* arena, ICombatUnit* unit) {
	IHero* hero = owner_hero(unit);
	if (!hero) return;

	int max = unit->max_mana();
	int mana = unit->current_mana();
	if (mana >= max) return;
	int gain = 0;
	bool harness = hero->has_artifact(ARTIFACT_RUNIC_WAR_HARNESS);
	bool stick = hero->has_artifact(ARTIFACT_BEGINNER_MAGIC_STICK);
	if (stick) gain += magic_stick_mana;
	if (harness) gain += max / harness_mana_divisor;
	if (gain <= 0) return;

	int value = mana + gain < max ? mana + gain : max;
	writeLog(INFO, "ArtifactRoutines: turn mana " + std::to_string(mana) + " -> " + std::to_string(value));
	set_mana(arena, unit, value);
	int stick_gain = !stick ? 0 : value - mana < magic_stick_mana ? value - mana : magic_stick_mana;
	int harness_gain = value - mana - stick_gain;
	if (stick) {
		queue_trigger_visual(arena, unit, magic_stick_visual);
		queue_log_line(arena, magic_stick_log, unit, nullptr, stick_gain);
	}
	if (harness) {
		queue_trigger_visual(arena, unit, war_harness_visual);
		if (harness_gain > 0) queue_log_line(arena, war_harness_log, unit, nullptr, harness_gain);
	}
}

void artifact_teach_spells(IHero* hero) {
	if (hero->has_artifact(ARTIFACT_SENTINELS_BLADE)) hero->learn_spell(SPELL_BLADE_BARRIER, true);
}

void artifact_routines_turn(int* manager, ICombatUnit* unit) {
	IArena* arena = combat_arena(manager);
	if (!arena) return;
	ICombat* combat = arena->combat();
	if (!combat) return;
	for (int side = 0; side < 2; side++) sentinel_blade(arena, combat, side, unit);
	if (unit->hero_interface()) hero_turn_mana(arena, unit);
	else if (is_creature(unit)) angel_encourage(arena, combat, unit);
}

// War set: the side's living creature stacks of tier 1 to 3 act next. Returns how many.
static int war_leader(IArena* arena, ICombatArmy* side) {
	SideUnits units(side);
	int count = 0;
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (!unit || !unit->combat_stack() || unit->is_dead()) continue;
		if (((ICombatStack*)unit->combat_stack())->tier() > war4_max_tier) continue;
		post_set_atb(arena, unit, war4_atb);
		queue_trigger_visual(arena, unit, war_set_stack_visual);
		count++;
	}
	return count;
}

// The routines of one side's hero for the death of an enemy unit.
static void enemy_death(IArena* arena, ICombatArmy* side) {
	IHero* hero = side_hero(side);
	ICombatUnit* hero_unit = side_hero_unit(side);
	if (!hero || !hero_unit) return;

	int max = hero_unit->max_mana();
	int mana = hero_unit->current_mana();
	int value = mana;
	if (hero->has_artifact(ARTIFACT_RUNIC_WAR_AXE) && value < max) value += (max - value) / war_axe_mana_divisor;
	int axe_gain = value - mana;
	bool genji = hero->artifact_set_count(ARTIFACT_SET_GENJI) >= 4;
	if (genji) value += genji4_base_mana + hero->level();
	if (value != mana) {
		writeLog(INFO, "ArtifactRoutines: enemy death mana " + std::to_string(mana) + " -> " + std::to_string(value));
		set_mana(arena, hero_unit, value);
		if (axe_gain) {
			queue_trigger_visual(arena, hero_unit, war_axe_visual);
			queue_log_line(arena, war_axe_log, hero_unit, nullptr, axe_gain);
		}
		if (genji) {
			queue_trigger_visual(arena, hero_unit, genji_set_visual);
			queue_log_line(arena, genji_set_log, hero_unit, nullptr, genji4_base_mana + hero->level());
		}
	}
	if (genji) post_set_atb(arena, hero_unit, genji4_atb);
	if (hero->artifact_set_count(ARTIFACT_SET_WAR) >= 4) {
		writeLog(INFO, "ArtifactRoutines: enemy death, War set ATB");
		if (war_leader(arena, side) > 0) {
			queue_trigger_visual(arena, hero_unit, war_set_visual);
			queue_log_line(arena, war_set_log, hero_unit);
		}
	}
}

// unit = the unit that died
static void __stdcall combat_death(int* manager, ICombatUnit* unit) {
	if (!unit || !combat_has_script(manager) || engine_object_released((int*)unit) || unit->spawn()) return;
	ICombat* combat = (ICombat*)unit->combat();
	if (!combat) return;
	IArena* arena = combat_arena(manager);
	if (!arena) return;
	ICombatArmy* side = unit->side();
	for (int i = 0; i < 2; i++) {
		ICombatArmy* army = combat->army(i);
		if (!army) continue;
		if (army == side) friendly_death(arena, combat, i, unit);
		else enemy_death(arena, army);
		if (is_creature(unit) && side_hero(army) && side_hero(army)->artifact_set_count(ARTIFACT_SET_DRAGON) >= 4) {
			dragon_set(arena, army, i);
		}
	}
}

// esi = combat script manager (only reached when this machine has the combat script)
__declspec(naked) void CombatStartFork() {
	__asm
	{
		pushad
		push esi
		call combat_start
		popad
		push 0x2000
		jmp [CombatStart_return]
	}
}

// ecx = combat script manager, [esp+4] = unit
__declspec(naked) void CombatDeathFork() {
	__asm
	{
		pushad
		push dword ptr [esp + 0x24]
		push ecx
		call combat_death
		popad
		sub esp, 0x0C
		push esi
		push edi
		jmp [CombatDeath_return]
	}
}
