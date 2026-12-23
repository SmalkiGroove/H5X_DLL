#include "pch.h"
#include "events/Stats.h"

// Motivation: +1 morale to the hero's troops.

static void raise_morale(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_MOTIVATION) > 0) stat.value += 1;
}

SKILL(Motivation) {
	stats::hero_morale.add(step::flat, raise_morale);
}
