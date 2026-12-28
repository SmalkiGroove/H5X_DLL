#include "pch.h"
#include "events/Stats.h"

// Sheer Strength: +2 Attack (the +2 Defense is the game's own grant)

static void raise_attack(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_SHEER_STRENGTH) > 0) stat.value += 2;
}

SKILL(SheerStrength) {
	stats::primary_attack.add(step::flat, raise_attack);
}
