#include "pch.h"
#include "events/Stats.h"

// Arcane Excellence: +3 Spellpower

static void raise_spellpower(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_ARCANE_EXCELLENCE) > 0) stat.value += 3;
}

SKILL(ArcaneExcellence) {
	stats::primary_spellpower.add(step::flat, raise_spellpower);
}
