#include "pch.h"
#include "events/Stats.h"

// (156) Barbarian Cuirass: about +3% health to the hero's creatures (a 32nd of the creature's health).

static void raise_health(HealthStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_BARBARIAN_CUIRASS)) stat.value += stat.base_health / 32;
}

ARTIFACT(BarbarianCuirass) {
	stats::creature_health.add(step::flat, raise_health);
}
