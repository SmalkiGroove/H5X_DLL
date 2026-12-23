#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (162) Dawn Gleam: the hero's creatures have Child of Light

static void grant(AbilityQuery& rule) {
	rule.grant_with_artifact(ABILITY_BOND_OF_LIGHT, ARTIFACT_DAWN_GLEAM);
}

ARTIFACT(DawnGleam) {
	stats::creature_ability.add(step::rule, grant);
}
