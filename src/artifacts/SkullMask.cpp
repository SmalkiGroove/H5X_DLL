#include "pch.h"
#include "events/Stats.h"

// (143) Skull Mask: enemy creatures have -8% initiative.

static void lower_initiative(EnemyRate& stat) {
	stat.value *= 1.0f - 0.08f * count_equipped_artifact(stat.enemy->inventory(), ARTIFACT_SKULL_MASK);
}

ARTIFACT(SkullMask) {
	stats::enemy_creature_initiative.add(step::percent, lower_initiative);
}
