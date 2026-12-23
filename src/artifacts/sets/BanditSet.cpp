#include "pch.h"
#include "types/Abilities.h"
#include "types/Artifacts.h"
#include "events/Stats.h"

// BANDIT ARTIFACT SET (28)
// 5: hero's creatures get +1 speed and ABILITY_NO_ENEMY_RETALIATION (shared has_ability hook,
//    events/AbilityHooks.cpp; the attack code reads ability 5 through CombatUnit +0x28C)
// No patch of its own.

static const int bandit5_speed = 1;

static int bandit_pieces(IHero* hero) {
	return hero ? hero->artifact_set_count(ARTIFACT_SET_BANDIT) : 0;
}

// Ability 5, through the shared has_ability hook (events/AbilityHooks.cpp)
static int artfset_bandit_ability(ICombatUnit* unit, int ability) {
	if (ability != ABILITY_NO_ENEMY_RETALIATION) return 0;
	return bandit_pieces(owner_hero(unit)) >= 5;
}

static void raise_speed(HeroStat& stat) {
	if (bandit_pieces(stat.hero) >= 5) stat.value += bandit5_speed;
}

static void grant_ability(ListAbilityQuery& rule) {
	if (artfset_bandit_ability(rule.unit, rule.ability)) rule.granted = true;
}

ARTIFACT_SET(BanditSet) {
	stats::creature_list_ability.add(step::rule, grant_ability);
	stats::creature_speed.add(step::flat, raise_speed);
}
