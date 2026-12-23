#include "pch.h"
#include "events/Stats.h"

// (169) Ring of Supernatural Strength: +3 health to the hero's creatures.

static void raise_health(HealthStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_RING_OF_STRENGTH)) stat.value += 3;
}

ARTIFACT(RingOfStrength) {
	stats::creature_health.add(step::flat, raise_health);
}
