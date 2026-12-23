#include "pch.h"
#include "events/Stats.h"

// (118) Genji's Sandals: +1 initiative to the hero.

static void change_initiative(HeroInitiative& stat) {
	if (stat.hero->has_artifact(ARTIFACT_GENJIS_SANDALS)) stat.value += 1.0f;
}

ARTIFACT(GenjisSandals) {
	stats::hero_initiative.add(step::flat, change_initiative);
}
