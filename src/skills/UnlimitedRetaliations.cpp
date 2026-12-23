#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Unlimited Retaliations: the hero's creatures have Unlimited Retaliation

static void grant(AbilityQuery& rule) {
	rule.grant_with_perk(ABILITY_UNLIMITED_RETALIATION, PERK_UNLIMITED_RETALIATIONS);
}

SKILL(UnlimitedRetaliations) {
	stats::creature_ability.add(step::rule, grant);
}
