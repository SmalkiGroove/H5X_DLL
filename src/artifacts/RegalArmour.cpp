#include "pch.h"
#include "events/Stats.h"

// (100) Regal Armour: about +6% health to the hero's creatures, rounded up (a 16th of the creature's health, +1).

static void raise_health(HealthStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_REGAL_ARMOUR)) stat.value += stat.base_health / 16 + 1;
}

ARTIFACT(RegalArmour) {
	stats::creature_health.add(step::flat, raise_health);
}
