#include "pch.h"
#include "events/Stats.h"

// (99) Cursed Dices: enemy creatures have -2 luck (the -1 morale of the wearer is in the artifact data).

static void lower_luck(EnemyStat& stat) {
	stat.value -= 2 * count_equipped_artifact(stat.enemy->inventory(), ARTIFACT_CURSED_DICES);
}

ARTIFACT(CursedDices) {
	stats::creature_luck.add(step::flat, lower_luck);
}
