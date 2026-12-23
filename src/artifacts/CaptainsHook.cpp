#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (130) Captain's Hook: the hero's creatures have Wound

static void grant(AbilityQuery& rule) {
	rule.grant_with_artifact(ABILITY_WOUND, ARTIFACT_CAPTAINS_HOOK);
}

ARTIFACT(CaptainsHook) {
	stats::creature_ability.add(step::rule, grant);
}
