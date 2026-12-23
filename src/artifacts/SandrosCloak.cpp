#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Sandro's Cloak: enemy creatures lose their immunity to mind control

static void remove(AbilityQuery& rule) {
	if (rule.ability == ABILITY_IMMUNITY_TO_MIND_CONTROL && rule.sandro_hero && rule.sandro_hero->has_artifact(ARTIFACT_SANDROS_CLOAK))
		rule.removed = true;
}

ARTIFACT(SandrosCloak) {
	stats::creature_ability.add(step::rule, remove);
}
