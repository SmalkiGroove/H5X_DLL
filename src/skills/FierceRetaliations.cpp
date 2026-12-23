#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Fierce Retaliations: the hero's creatures have Fierce Retaliation

static void grant(AbilityQuery& rule) {
	rule.grant_with_perk(ABILITY_FIERCE_RETALIATION, PERK_FIERCE_RETALIATIONS);
}

SKILL(FierceRetaliations) {
	stats::creature_ability.add(step::rule, grant);
}
