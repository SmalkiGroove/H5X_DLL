#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Block Corruption (Sandro's Cloak still removes it): the hero's creatures have immunity to mind control

static void grant(AbilityQuery& rule) {
	rule.grant_with_perk(ABILITY_IMMUNITY_TO_MIND_CONTROL, PERK_CORRUPTION_IMMUNE);
}

SKILL(BlockCorruption) {
	stats::creature_ability.add(step::rule, grant);
}
