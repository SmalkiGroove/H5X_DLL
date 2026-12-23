#include "pch.h"
#include "types/Artifacts.h"
#include "types/Creatures.h"
#include "types/HeroClasses.h"
#include "types/Spells.h"
#include "ArtifactRoutines.h"
#include "CombatRoutines.h"
#include "CombatFeedback.h"
#include "LuaScript.h"
#include <set>
#include <string>
#include <vector>

// ARTIFACTS AND ARTIFACT SETS, in combat (their description texts)
// (192-195) Orbs of Air / Earth / Fire / Water: a stack of elementals of the kind joins the hero's army at the start of
// combats (10 + 20% of the maximum mana, so it scales with Knowledge).
// Necropolis set (14), 4 pieces: a stack of Bone Dragons (hero level) is summoned when combat starts; Spectral Dragons for
// a Necropolis hero.
// Bestial set (29), 4 pieces: a random beast is called at the start of combats, (((10 - tier) ^ 3 + tier) / 2) of them.
// Dragon set (19), 4 pieces: the Legendary Dragon is summoned when any stack of creatures is killed; 6 pieces: when combat
// starts; 8 pieces: with 100% ATB. For Raelag (specialization text) the set instead adds a permanent dungeon dragon to a
// dragon stack of the army, or summons a temporary stack of Cave Dragons without one. Once per side and combat.
// (80) Beginner Magic Stick: restores 2 mana per combat turn of the hero.
// (82) Runic War Harness: restores 5% of the maximum mana per combat turn.
// Haven set (11), 4 pieces, Haven hero: the Angels of the army Encourage a random ally each turn (free, the turn is kept).
// (144) Sentinel's Blade: when the hero spawns a Blade Barrier, adjacent enemies are forced to attack it. Equipping the
// blade also teaches the spell (artifact_teach_spells).
// (81) Runic War Axe: restores 25% of the missing mana every time an enemy stack is killed.
// Genji set (22), 4 pieces: when an enemy stack is killed, the hero gains 100% ATB and 10 + level mana, above the maximum
// if need be (the adventure map Lua turns the excess into experience after the combat).
// War set (24), 4 pieces: the creatures of tier 1, 2 and 3 gain 100% ATB when an enemy stack is killed.
// (183) Moon Charm: revives the first friendly creature stack that dies in combat, with its starting size; it is not lost
// after the battle.
// What each trigger shows and its combat log line are its own entries in CombatVisuals.h. A destroyed spawned object
// (Blade Barrier) is not a stack: it triggers none of the death effects.

static const int magic_stick_mana = 2;
static const int harness_mana_divisor = 20;       // 5% of the maximum
static const int war_axe_mana_divisor = 4;        // 25% of the missing mana
static const int genji_base_mana = 10;            // plus the hero level
static const int war_set_max_tier = 3;
static const float atb_full = 1.0f;
static const float atb_empty = 0.0f;

static const int beasts[] = { CREATURE_GRIFFIN, CREATURE_UNICORN, CREATURE_WYVERN, CREATURE_HYDRA, CREATURE_NIGHTMARE,
	CREATURE_WOLF, CREATURE_MANTICORE, CREATURE_SNOW_APE, CREATURE_CAVE_SPIDER, CREATURE_BASILISK };

// Columns from the hero's end of the battlefield
static const int orb_column_offset = 0;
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
static bool moon_charm_used[2];
static bool dragon_summoned[2];
static std::set<std::string> seen_spawns;      // script names of the spawned objects already handled

void artifact_teach_spells(IHero* hero) {
	if (hero->has_artifact(ARTIFACT_SENTINELS_BLADE)) hero->learn_spell(SPELL_BLADE_BARRIER, true);
}

// A summoned stack of the side, with its visual on the hero and its combat log line
static ICombatUnit* summon(Battle& battle, int side, ICombatUnit* hero_unit, int type, int count, int offset,
	const TriggerVisual& visual, const TriggerLog& log) {
	combat_visual(battle, hero_unit, visual);
	ICombatUnit* stack = add_stack_at_side(battle, side, type, count, offset, true);
	if (stack) combat_log(battle, log, hero_unit, stack, stack->count());
	return stack;
}

static void dragon_set(Battle& battle, int side, IHero* hero, ICombatUnit* hero_unit) {
	if (dragon_summoned[side]) return;
	dragon_summoned[side] = true;
	ICombatArmy* army = battle.combat->army(side);
	bool full_atb = hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 8;
	bool raelag = is_hero_named(hero, "Raelag");

	if (raelag) {
		for (ICombatUnit* unit : creature_stacks(army)) {
			if (creature_family(unit) != CREATURE_DEEP_DRAGON) continue;
			// The stack is replaced by a bigger one under the same name, at the same place
			std::string name = unit_name(battle.combat, unit);
			int type = creature_type(unit);
			int count = unit->count() + 1;
			float atb = unit->atb();
			int position[4] = { 0 };
			unit->position(position);
			combat_log(battle, raelag_dragon_log, hero_unit, unit, count);
			remove_unit(unit);
			ICombatUnit* stack = add_stack(battle, army, type, count, position[0], position[1], name, false);
			if (!stack) return;
			combat_starting_army(side)[name] = count;
			stack->set_atb(full_atb ? atb_full : atb);
			combat_visual(battle, stack, raelag_dragon_stack_visual);
			return;
		}
	}
	ICombatUnit* dragon = summon(battle, side, hero_unit, raelag ? CREATURE_DEEP_DRAGON : CREATURE_LEGENDARY_DRAGON, 1,
		dragon_column_offset, dragon_set_visual, dragon_set_log);
	if (dragon && full_atb) dragon->set_atb(atb_full);
}

void artifact_combat_start(Battle& battle) {
	seen_spawns.clear();
	for (int side = 0; side < 2; side++) {
		moon_charm_used[side] = false;
		dragon_summoned[side] = false;
	}
	for (int side = 0; side < 2; side++) {
		ICombatArmy* army = battle.combat->army(side);
		IHero* hero = army ? side_hero(army) : nullptr;
		ICombatUnit* hero_unit = army ? side_hero_unit(army) : nullptr;
		if (!hero || !hero_unit) continue;

		for (const Orb& orb : orbs) {
			if (!hero->has_artifact(orb.artifact)) continue;
			summon(battle, side, hero_unit, orb.elemental, 10 + hero_unit->max_mana() / 5, orb_column_offset, *orb.visual,
				*orb.log);
		}
		if (hero->artifact_set_count(ARTIFACT_SET_NECRO) >= 4 && hero->level() > 0) {
			int hero_class = hero->hero_class();
			bool necropolis = hero_class == HERO_CLASS_NECROPOLIS_MIGHT || hero_class == HERO_CLASS_NECROPOLIS_MAGIC;
			summon(battle, side, hero_unit, necropolis ? CREATURE_HORROR_DRAGON : CREATURE_BONE_DRAGON, hero->level(), 0,
				necro_set_visual, necro_set_log);
		}
		if (hero->artifact_set_count(ARTIFACT_SET_BESTIAL) >= 4) {
			int beast = beasts[battle.random(sizeof(beasts) / sizeof(beasts[0]))];
			int tier = get_creature_data(beast)[0x8C / 4];
			int weak = 10 - tier;
			summon(battle, side, hero_unit, beast, (weak * weak * weak + tier) / 2, beast_column_offset, bestial_set_visual,
				bestial_set_log);
		}
		if (hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 6) dragon_set(battle, side, hero, hero_unit);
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

// Sentinel's Blade: the new Blade Barriers of the side are attacked by the enemy stacks next to them, once per stack. The
// attack costs the stack its turn.
static void sentinel_blade(Battle& battle, int side) {
	ICombatArmy* army = battle.combat->army(side);
	ICombatArmy* enemy_army = battle.combat->army(1 - side);
	if (!army || !enemy_army) return;
	IHero* hero = side_hero(army);
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (!hero || !hero_unit || !hero->has_artifact(ARTIFACT_SENTINELS_BLADE)) return;

	std::vector<ICombatUnit*> barriers;
	{
		SideUnits units(army);
		for (int i = 0; i < units.size(); i++) {
			ICombatUnit* unit = units[i];
			if (!unit || !unit->spawn() || unit->is_dead()) continue;
			std::string name = unit_name(battle.combat, unit);
			if (!seen_spawns.insert(name).second) continue;
			if (name.find("SPELL_BLADE_BARRIER") != std::string::npos) barriers.push_back(unit);
		}
	}
	if (barriers.empty()) return;

	std::set<ICombatUnit*> attacked;
	for (ICombatUnit* barrier : barriers) {
		for (ICombatUnit* enemy : creature_stacks(enemy_army)) {
			if (engine_object_released((int*)barrier) || barrier->is_dead()) break;
			if (attacked.count(enemy) || !adjacent(enemy, barrier)) continue;
			if (attacked.empty()) combat_visual(battle, hero_unit, sentinel_blade_visual);
			attacked.insert(enemy);
			combat_log(battle, sentinel_blade_log, hero_unit, enemy);
			strike(battle, enemy, barrier);
			enemy->set_atb(atb_empty);
		}
	}
	writeLog(INFO, "ArtifactRoutines: Sentinel's Blade, " + std::to_string(attacked.size()) + " forced attacks");
}

void artifact_between_actions(Battle& battle) {
	for (int side = 0; side < 2; side++) sentinel_blade(battle, side);
}

// Haven set: the Angel whose turn starts casts Encourage on a random ally.
static void angel_encourage(Battle& battle, ICombatUnit* angel, IHero* hero, ICombatUnit* hero_unit) {
	if (hero->artifact_set_count(ARTIFACT_SET_HAVEN) < 4) return;
	int hero_class = hero->hero_class();
	if (hero_class != HERO_CLASS_HAVEN_MIGHT && hero_class != HERO_CLASS_HAVEN_MAGIC) return;

	std::vector<ICombatUnit*> allies;
	for (ICombatUnit* ally : creature_stacks(angel->side())) {
		if (ally != angel) allies.push_back(ally);
	}
	// In a random order until the game accepts one (some creatures cannot be encouraged)
	while (!allies.empty()) {
		int pick = battle.random((int)allies.size());
		Battle start = battle;
		if (cast_free(battle, angel, SPELL_ENCOURAGE, allies[pick])) {
			combat_log(start, haven_set_log, angel);
			combat_visual(start, hero_unit, haven_set_visual);
			return;
		}
		allies.erase(allies.begin() + pick);
	}
}

static void hero_turn_mana(Battle& battle, IHero* hero, ICombatUnit* hero_unit) {
	int max = hero_unit->max_mana();
	int mana = hero_unit->current_mana();
	if (mana >= max) return;
	bool stick = hero->has_artifact(ARTIFACT_BEGINNER_MAGIC_STICK);
	bool harness = hero->has_artifact(ARTIFACT_RUNIC_WAR_HARNESS);
	int stick_gain = 0;
	int harness_gain = 0;
	if (stick) stick_gain = max - mana < magic_stick_mana ? max - mana : magic_stick_mana;
	if (harness) {
		harness_gain = max / harness_mana_divisor;
		if (harness_gain > max - mana - stick_gain) harness_gain = max - mana - stick_gain;
	}
	if (stick_gain + harness_gain <= 0) return;
	hero_unit->set_current_mana(mana + stick_gain + harness_gain);
	if (stick_gain > 0) {
		combat_log(battle, magic_stick_log, hero_unit, nullptr, stick_gain);
		combat_visual(battle, hero_unit, magic_stick_visual);
	}
	if (harness_gain > 0) {
		combat_log(battle, war_harness_log, hero_unit, nullptr, harness_gain);
		combat_visual(battle, hero_unit, war_harness_visual);
	}
}

void artifact_turn(Battle& battle, ICombatUnit* unit) {
	IHero* hero = side_hero(unit->side());
	ICombatUnit* hero_unit = side_hero_unit(unit->side());
	if (!hero || !hero_unit) return;
	if (unit->hero_interface()) hero_turn_mana(battle, hero, unit);
	else if (is_creature(unit) && creature_family(unit) == CREATURE_ANGEL) angel_encourage(battle, unit, hero, hero_unit);
}

// The effects of the hero whose stack died
static void friendly_death(Battle& battle, int side, ICombatUnit* unit, IHero* hero, ICombatUnit* hero_unit) {
	if (moon_charm_used[side] || !hero->has_artifact(ARTIFACT_MOON_CHARM)) return;
	std::string name = unit_name(battle.combat, unit);
	auto entry = combat_starting_army(side).find(name);
	if (entry == combat_starting_army(side).end()) return;       // summoned
	moon_charm_used[side] = true;
	int position[4] = { 0 };
	unit->position(position);
	writeLog(INFO, "ArtifactRoutines: Moon Charm revives " + name + ", " + std::to_string(entry->second));
	ICombatUnit* revived = add_stack(battle, battle.combat->army(side), creature_type(unit), entry->second, position[0],
		position[1], name, false);
	if (!revived) return;
	combat_log(battle, moon_charm_log, hero_unit, revived, revived->count());
	combat_visual(battle, revived, moon_charm_visual);
}

// The effects of the hero whose enemy lost a stack
static void enemy_death(Battle& battle, int side, IHero* hero, ICombatUnit* hero_unit) {
	int max = hero_unit->max_mana();
	int mana = hero_unit->current_mana();
	if (hero->has_artifact(ARTIFACT_RUNIC_WAR_AXE) && mana < max) {
		int gain = (max - mana) / war_axe_mana_divisor;
		if (gain > 0) {
			mana += gain;
			hero_unit->set_current_mana(mana);
			combat_log(battle, war_axe_log, hero_unit, nullptr, gain);
			combat_visual(battle, hero_unit, war_axe_visual);
		}
	}
	if (hero->artifact_set_count(ARTIFACT_SET_GENJI) >= 4) {
		int gain = genji_base_mana + hero->level();
		hero_unit->set_current_mana(mana + gain);
		hero_unit->set_atb(atb_full);
		combat_log(battle, genji_set_log, hero_unit, nullptr, gain);
		combat_visual(battle, hero_unit, genji_set_visual);
	}
	if (hero->artifact_set_count(ARTIFACT_SET_WAR) >= 4) {
		std::vector<ICombatUnit*> boosted;
		for (ICombatUnit* unit : creature_stacks(battle.combat->army(side))) {
			if (((ICombatStack*)unit->combat_stack())->tier() <= war_set_max_tier) boosted.push_back(unit);
		}
		if (boosted.empty()) return;
		combat_log(battle, war_set_log, hero_unit);
		combat_visual(battle, hero_unit, war_set_visual);
		for (ICombatUnit* unit : boosted) {
			unit->set_atb(atb_full);
			combat_visual(battle, unit, war_set_stack_visual);
		}
	}
}

void artifact_death(Battle& battle, ICombatUnit* unit) {
	if (!is_creature(unit)) return;
	ICombatArmy* lost = unit->side();
	for (int side = 0; side < 2; side++) {
		ICombatArmy* army = battle.combat->army(side);
		IHero* hero = army ? side_hero(army) : nullptr;
		ICombatUnit* hero_unit = army ? side_hero_unit(army) : nullptr;
		if (!hero || !hero_unit) continue;
		if (army == lost) friendly_death(battle, side, unit, hero, hero_unit);
		else enemy_death(battle, side, hero, hero_unit);
		if (hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 4) dragon_set(battle, side, hero, hero_unit);
	}
}
