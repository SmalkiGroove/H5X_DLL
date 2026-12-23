#include "pch.h"
#include "events/Stats.h"

// Intimidating Voice: enemy creatures have -1 morale.

static void lower_morale(EnemyStat& stat) {
	if (stat.enemy->skill_mastery(PERK_INTIMIDATING_VOICE) > 0) stat.value -= 1;
}

SKILL(IntimidatingVoice) {
	stats::creature_morale.add(step::flat, lower_morale);
}
