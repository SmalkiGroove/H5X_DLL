#include "pch.h"
#include "events/Stats.h"

// Last Stand: +1 morale to the hero's troops.

static void raise_morale(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_LAST_STAND) > 0) stat.value += 1;
}

SKILL(LastStand) {
	stats::hero_morale.add(step::flat, raise_morale);
}
