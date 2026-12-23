#include "pch.h"
#include "events/Stats.h"

// Precision: +2 luck to the hero's troops.

static void raise_luck(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_PRECISION) > 0) stat.value += 2;
}

SKILL(Precision) {
	stats::hero_luck.add(step::flat, raise_luck);
}
