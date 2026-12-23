#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (146) Barbarian Cape: the hero's creatures lose Cowardice

static void remove(AbilityQuery& rule) {
	if (rule.ability == ABILITY_COWARDICE && rule.hero && rule.hero->has_artifact(ARTIFACT_BARBARIAN_CAPE)) rule.removed = true;
}

ARTIFACT(BarbarianCape) {
	stats::creature_ability.add(step::rule, remove);
}
