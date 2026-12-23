#include "pch.h"
#include "events/Stats.h"

// (132) Butcher Glaive: +15% melee damage

static void damage(DamageFactor& stat) {
	if (stat.hero->has_artifact(ARTIFACT_BUTCHER_GLAIVE)) stat.value *= 1.15f;
}

ARTIFACT(ButcherGlaive) {
	stats::melee_damage.add(step::percent, damage);
}
