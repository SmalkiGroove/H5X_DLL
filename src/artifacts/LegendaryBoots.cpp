#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (160) Legendary Boots: the hero's creatures have Rider Charge

static void grant(AbilityQuery& rule) {
	rule.grant_with_artifact(ABILITY_RIDER_CHARGE, ARTIFACT_LEGENDARY_BOOTS);
}

ARTIFACT(LegendaryBoots) {
	stats::creature_ability.add(step::rule, grant);
}
