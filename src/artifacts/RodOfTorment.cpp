#include "pch.h"
#include "events/Stats.h"

// (125) Rod of Torment: enemy creatures have -2 morale.

static void lower_morale(EnemyStat& stat) {
	if (stat.enemy->has_artifact(ARTIFACT_ROD_OF_TORMENT)) stat.value -= 2;
}

ARTIFACT(RodOfTorment) {
	stats::creature_morale.add(step::flat, lower_morale);
}
