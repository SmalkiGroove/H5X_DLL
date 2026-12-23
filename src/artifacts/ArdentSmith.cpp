#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (163) Ardent Smith: the hero's creatures have Flame Wave

static void grant(AbilityQuery& rule) {
	rule.grant_with_artifact(ABILITY_FLAMEWAVE, ARTIFACT_ARDENT_SMITH);
}

ARTIFACT(ArdentSmith) {
	stats::creature_ability.add(step::rule, grant);
}
