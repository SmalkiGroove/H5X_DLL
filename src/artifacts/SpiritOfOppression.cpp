#include "pch.h"
#include "events/Stats.h"

// (175) Spirit of Oppression: enemy creatures have -1 morale and luck.

static void lower_stat(EnemyStat& stat) {
	if (stat.enemy->has_artifact(ARTIFACT_SPIRIT_OF_OPPRESSION)) stat.value -= 1;
}

ARTIFACT(SpiritOfOppression) {
	stats::creature_morale.add(step::flat, lower_stat);
	stats::creature_luck.add(step::flat, lower_stat);
}
