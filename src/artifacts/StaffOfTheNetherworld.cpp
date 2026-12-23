#include "pch.h"
#include "events/Stats.h"

// (6) Staff of the Netherworld: enemy creatures have -15% initiative (replaces the vanilla effect).

static void lower_initiative(EnemyRate& stat) {
	stat.value *= 1.0f - 0.15f * count_equipped_artifact(stat.enemy->inventory(), ARTIFACT_STAFF_OF_THE_NETHERWORLD);
}

ARTIFACT(StaffOfTheNetherworld) {
	stats::enemy_creature_initiative.add(step::percent, lower_initiative);
}
