#include "pch.h"
#include "events/Stats.h"

// (152) Collar of Primal Rage: the hero's rage users start the combat with +100 rage points

static void rage(HeroStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_COLLAR_OF_PRIMAL_RAGE)) stat.value += 100;
}

ARTIFACT(CollarOfPrimalRage) {
	stats::starting_rage.add(step::flat, rage);
}
