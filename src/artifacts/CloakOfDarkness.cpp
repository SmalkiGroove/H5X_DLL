#include "pch.h"
#include "events/Stats.h"

// (164) Cloak of Darkness: enemy creatures have -1 luck.

static void lower_luck(EnemyStat& stat) {
	if (stat.enemy->has_artifact(ARTIFACT_CLOAK_OF_DARKNESS)) stat.value -= 1;
}

ARTIFACT(CloakOfDarkness) {
	stats::creature_luck.add(step::flat, lower_luck);
}
