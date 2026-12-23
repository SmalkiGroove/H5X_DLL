#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// (142) Crag Hack's Helmet: the hero's creatures have Battle Rage

static void grant(AbilityQuery& rule) {
	rule.grant_with_artifact(ABILITY_BATTLE_RAGE, ARTIFACT_BARBARIAN_HELMET);
}

ARTIFACT(CragHacksHelmet) {
	stats::creature_ability.add(step::rule, grant);
}
