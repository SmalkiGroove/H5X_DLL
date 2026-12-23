#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroClasses.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "CombatRoutines.h"
#include "CombatFeedback.h"
#include <vector>

// HAVEN HERO SPECIALIZATIONS, in combat (their description texts)
// Siege Engineer: the ballista fires a salvo at random enemies at the start of combat, 1 shot + 1 every 10 hero levels.
// Archer Commander: Archers start combats with 100% ATB.
// Infantry Commander: Footmen use Warm-Up at the start of combat.
// Cavalry Commander: the hero uses Retaliation Strike on the largest stack of Cavaliers at the start of combat.
// White Knight: the hero casts Prayer at the start of combat.
// Beloved of the People: the Peasants act immediately after the hero's turn.
// Protector of Elrath: the hero casts Endurance on a random friendly creature for free each turn.
// Sky Rider: Griffins dive instantly (the Battle Dive of unevolved Griffins is already given by the exe, 0x008A3736).
// Each effect has its visual and combat log line in CombatVisuals.h. The other parts of these specializations (stat
// bonuses, taxes, stables...) are elsewhere. Heroes with the same specialization in other factions are told apart by
// their class. Beloved of the People has no specialization ID in the hero data: Maeve by name.

static const float atb_full = 1.0f;

static bool is_haven(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_HAVEN_MIGHT || hero_class == HERO_CLASS_HAVEN_MAGIC;
}

static std::vector<ICombatUnit*> family_stacks(ICombatArmy* army, int family) {
	std::vector<ICombatUnit*> stacks;
	for (ICombatUnit* unit : creature_stacks(army)) {
		if (creature_family(unit) == family) stacks.push_back(unit);
	}
	return stacks;
}

static void siege_engineer(Battle& battle, int side, IHero* hero, ICombatUnit* hero_unit) {
	if (!hero->has_spec(HERO_SPEC_WAR_MACHINES) || !is_haven(hero)) return;
	ICombatUnit* ballista = side_ballista(battle.combat->army(side));
	if (!ballista) return;
	int shots = 1 + hero->level() / 10;
	writeLog(INFO, "HeroRoutines: Siege Engineer, " + std::to_string(shots) + " shots");
	combat_log(battle, siege_engineer_log, hero_unit);
	combat_visual(battle, ballista, siege_engineer_visual);
	for (int shot = 0; shot < shots && !ballista->is_dead(); shot++) {
		std::vector<ICombatUnit*> targets = creature_stacks(battle.combat->army(1 - side));
		if (targets.empty()) return;
		shoot(battle, ballista, targets[battle.random((int)targets.size())]);
	}
}

static void archer_commander(Battle& battle, IHero* hero, ICombatArmy* army, ICombatUnit* hero_unit) {
	if (!hero->has_spec(HERO_SPEC_ARCHERS)) return;
	for (ICombatUnit* unit : family_stacks(army, CREATURE_ARCHER)) {
		combat_log(battle, archer_commander_log, hero_unit, unit);
		combat_visual(battle, unit, archer_commander_visual);
		unit->set_atb(atb_full);
	}
}

static void infantry_commander(Battle& battle, IHero* hero, ICombatArmy* army, ICombatUnit* hero_unit) {
	if (!hero->has_spec(HERO_SPEC_FOOTMEN)) return;
	for (ICombatUnit* unit : family_stacks(army, CREATURE_FOOTMAN)) {
		combat_log(battle, infantry_commander_log, hero_unit, unit);
		combat_visual(battle, unit, infantry_commander_visual);
		use_ability(battle, unit, SPELL_ABILITY_DASH);
	}
}

static void cavalry_commander(Battle& battle, IHero* hero, ICombatArmy* army, ICombatUnit* hero_unit) {
	if (!hero->has_spec(HERO_SPEC_JOUSTING)) return;
	ICombatUnit* largest = nullptr;
	for (ICombatUnit* unit : family_stacks(army, CREATURE_CAVALIER)) {
		if (!largest || unit->count() > largest->count()) largest = unit;
	}
	if (!largest) return;
	Battle start = battle;
	if (!cast_free(battle, hero_unit, SPELL_HOLY_CHARGE, largest)) {
		writeLog(INFO, "HeroRoutines: Retaliation Strike refused");
		return;
	}
	combat_log(start, cavalry_commander_log, hero_unit, largest);
	combat_visual(start, hero_unit, cavalry_commander_visual);
}

static void white_knight(Battle& battle, IHero* hero, ICombatUnit* hero_unit) {
	if (!hero->has_spec(HERO_SPEC_WHITE_KNIGHT)) return;
	Battle start = battle;
	if (!cast_free(battle, hero_unit, SPELL_PRAYER, nullptr)) {
		writeLog(INFO, "HeroRoutines: Prayer refused");
		return;
	}
	combat_log(start, white_knight_log, hero_unit);
	combat_visual(start, hero_unit, white_knight_visual);
}

void haven_combat_start(Battle& battle) {
	for (int side = 0; side < 2; side++) {
		ICombatArmy* army = battle.combat->army(side);
		IHero* hero = army ? side_hero(army) : nullptr;
		ICombatUnit* hero_unit = army ? side_hero_unit(army) : nullptr;
		if (!hero || !hero_unit) continue;
		archer_commander(battle, hero, army, hero_unit);
		infantry_commander(battle, hero, army, hero_unit);
		cavalry_commander(battle, hero, army, hero_unit);
		white_knight(battle, hero, hero_unit);
		siege_engineer(battle, side, hero, hero_unit);
	}
}

static void protector_of_elrath(Battle& battle, IHero* hero, ICombatArmy* army, ICombatUnit* hero_unit) {
	if (!hero->has_spec(HERO_SPEC_SACRED_HAMMER)) return;
	std::vector<ICombatUnit*> allies = creature_stacks(army);
	// In a random order until the game accepts one
	while (!allies.empty()) {
		int pick = battle.random((int)allies.size());
		Battle start = battle;
		if (cast_free(battle, hero_unit, SPELL_STONESKIN, allies[pick])) {
			combat_log(start, protector_of_elrath_log, hero_unit, allies[pick]);
			combat_visual(start, hero_unit, protector_of_elrath_visual);
			return;
		}
		allies.erase(allies.begin() + pick);
	}
	writeLog(INFO, "HeroRoutines: no creature to cast Endurance on");
}

void haven_turn(Battle& battle, ICombatUnit* unit) {
	if (!unit->hero_interface()) return;
	IHero* hero = side_hero(unit->side());
	if (hero) protector_of_elrath(battle, hero, unit->side(), unit);
}

static void beloved_of_the_people(Battle& battle, IHero* hero, ICombatArmy* army, ICombatUnit* hero_unit) {
	if (!is_hero_named(hero, "Maeve")) return;
	for (ICombatUnit* unit : family_stacks(army, CREATURE_PEASANT)) {
		combat_log(battle, beloved_of_the_people_log, hero_unit, unit);
		combat_visual(battle, unit, beloved_of_the_people_visual);
		unit->set_atb(atb_full);
	}
}

void haven_turn_end(Battle& battle, ICombatUnit* unit) {
	if (!unit->hero_interface()) return;
	IHero* hero = side_hero(unit->side());
	if (hero) beloved_of_the_people(battle, hero, unit->side(), unit);
}

bool haven_instant_dive(ICombat* combat, ICombatUnit* diver) {
	if (!diver->combat_stack() || creature_family(diver) != CREATURE_GRIFFIN) return false;
	IHero* hero = side_hero(diver->side());
	ICombatUnit* hero_unit = side_hero_unit(diver->side());
	if (!hero || !hero_unit || !hero->has_spec(HERO_SPEC_GRIFFINS)) return false;
	Battle battle = { combat, combat->animation_end() };
	combat_log(battle, sky_rider_log, hero_unit, diver);
	combat_visual(battle, hero_unit, sky_rider_visual);
	return true;
}
