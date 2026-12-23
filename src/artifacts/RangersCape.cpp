#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (182) Ranger's Cape: the hero's creatures have Agility

static void grant(AbilityQuery& rule) {
	rule.grant_with_artifact(ABILITY_AGILITY, ARTIFACT_RANGERS_CAPE);
}

ARTIFACT(RangersCape) {
	stats::creature_ability.add(step::rule, grant);
}
