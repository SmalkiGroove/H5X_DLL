#include "pch.h"
#include "events/Stats.h"

// (116) Genji's Hat: -1 mana

static void mana_cost(ManaCost& stat) {
	if (stat.hero->has_artifact(ARTIFACT_GENJIS_HAT)) stat.cost = at_least_one(stat.cost - 1);
}

ARTIFACT(GenjisHat) {
	stats::hero_mana_cost.add(mana_step::flat + 1, mana_cost);
}
