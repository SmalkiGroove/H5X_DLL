#include "pch.h"
#include "events/Stats.h"

// Despotism: -1 morale to the hero's troops.

static void lower_morale(HeroStat& stat) {
	if (stat.hero->skill_mastery(SKILL_DESPOTISM) > 0) stat.value -= 1;
}

SKILL(Despotism) {
	stats::hero_morale.add(step::flat, lower_morale);
}
