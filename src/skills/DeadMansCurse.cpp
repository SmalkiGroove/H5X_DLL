#include "pch.h"
#include "events/Stats.h"

// Dead Man's Curse: enemy creatures have -3 morale and luck.

static void lower_stat(EnemyStat& stat) {
	if (stat.enemy->skill_mastery(ULTI_DEAD_MANS_CURSE) > 0) stat.value -= 3;
}

SKILL(DeadMansCurse) {
	stats::creature_morale.add(step::flat, lower_stat);
	stats::creature_luck.add(step::flat, lower_stat);
}
