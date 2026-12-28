#include "pch.h"
#include "events/Stats.h"

// Occultism: +5 Spellpower

static void raise_spellpower(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_OCCULTISM) > 0) stat.value += 5;
}

SKILL(Occultism) {
	stats::primary_spellpower.add(step::flat, raise_spellpower);
}
