#include "pch.h"
#include "types/Abilities.h"
#include "types/Artifacts.h"
#include "types/HeroClasses.h"
#include "events/Stats.h"

// ORCS ARTIFACT SET (18)
// 4: hero's creatures have ABILITY_LIZARD_BITE (Beat-up in H5X) (shared has_ability hook, events/AbilityHooks.cpp)
// 4 Stronghold: hero's orcs start the combat with 100 rage points (events/StartingRageHooks.cpp)
// 6: hero's creatures get +2 speed and +2 morale (added to the hero's morale)
// 6 Stronghold: the starting rage points are 250 instead of 100
// No patch of its own.

static const int orcs4_starting_rage = 100;
static const int orcs6_starting_rage = 250;
static const int orcs6_speed = 2;
static const int orcs6_morale = 2;

static int orcs_pieces(IHero* hero) {
	return hero ? hero->artifact_set_count(ARTIFACT_SET_ORCS) : 0;
}

static bool is_stronghold_class(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_STRONGHOLD_MIGHT || hero_class == HERO_CLASS_STRONGHOLD_MAGIC;
}

// Ability 58, through the shared has_ability hook (events/AbilityHooks.cpp)
static int artfset_orcs_ability(ICombatUnit* unit, int ability) {
	if (ability != ABILITY_LIZARD_BITE) return 0;
	return orcs_pieces(owner_hero(unit)) >= 4;
}

static void raise_speed(HeroStat& stat) {
	if (orcs_pieces(stat.hero) >= 6) stat.value += orcs6_speed;
}

static void raise_morale(HeroStat& stat) {
	if (orcs_pieces(stat.hero) >= 6) stat.value += orcs6_morale;
}

static void add_rage(HeroStat& stat) {
	int pieces = orcs_pieces(stat.hero);
	if (pieces < 4 || !is_stronghold_class(stat.hero)) return;
	stat.value += pieces >= 6 ? orcs6_starting_rage : orcs4_starting_rage;
}

static void grant_ability(ListAbilityQuery& rule) {
	if (artfset_orcs_ability(rule.unit, rule.ability)) rule.granted = true;
}

ARTIFACT_SET(OrcsSet) {
	stats::creature_list_ability.add(step::rule, grant_ability);
	stats::starting_rage.add(step::flat, add_rage);
	stats::creature_speed.add(step::flat, raise_speed);
	stats::hero_morale.add(step::flat, raise_morale);
}
