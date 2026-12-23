#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Stun Training: the hero's creatures have Crushing Blow

static void grant(AbilityQuery& rule) {
	rule.grant_with_perk(ABILITY_CRUSHING_BLOW, PERK_STUN_TRAINING);
}

SKILL(StunTraining) {
	stats::creature_ability.add(step::rule, grant);
}
