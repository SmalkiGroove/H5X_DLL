#include "pch.h"
#include "events/Stats.h"

// (176) Crimson Scythe: enemy creatures have -1 morale.

static void lower_morale(EnemyStat& stat) {
	if (stat.enemy->has_artifact(ARTIFACT_CRIMSON_SCYTHE)) stat.value -= 1;
}

ARTIFACT(CrimsonScythe) {
	stats::creature_morale.add(step::flat, lower_morale);
}
