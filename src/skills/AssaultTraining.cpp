#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Assault Training: the hero's creatures have Violence

static void grant(AbilityQuery& rule) {
	rule.grant_with_perk(ABILITY_BRUTALITY, PERK_ASSAULT_TRAINING);
}

SKILL(AssaultTraining) {
	stats::creature_ability.add(step::rule, grant);
}
