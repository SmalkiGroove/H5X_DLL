#include "pch.h"
#include "events/Stats.h"

// (63) Cursed Ring: enemy creatures have -1 luck per ring (the game gave -2, replaced in LuckHooks.cpp).

static void lower_luck(EnemyStat& stat) {
	stat.value -= count_equipped_artifact(stat.enemy->inventory(), ARTIFACT_CURSED_RING);
}

ARTIFACT(CursedRing) {
	stats::creature_luck.add(step::flat, lower_luck);
}
