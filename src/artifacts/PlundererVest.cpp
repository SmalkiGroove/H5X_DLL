#include "pch.h"
#include "events/Stats.h"

// (128) Plunderer Vest: +1 health to the hero's creatures.

static void raise_health(HealthStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_PLUNDERER_VEST)) stat.value += 1;
}

ARTIFACT(PlundererVest) {
	stats::creature_health.add(step::flat, raise_health);
}
