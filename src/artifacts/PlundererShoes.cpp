#include "pch.h"
#include "events/Stats.h"

// (131) Plunderer Shoes: +1 initiative to the hero's creatures.

static void raise_initiative(HeroRate& stat) {
	if (stat.hero->has_artifact(ARTIFACT_PLUNDERER_SHOES)) stat.value += 1.0f;
}

ARTIFACT(PlundererShoes) {
	stats::creature_initiative.add(step::flat, raise_initiative);
}
