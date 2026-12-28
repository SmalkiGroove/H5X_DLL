#include "pch.h"
#include "events/Stats.h"

// Imbue Arrow: +1 Spellpower

static void raise_spellpower(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_IMBUE_ARROW) > 0) stat.value += 1;
}

SKILL(ImbueArrow) {
	stats::primary_spellpower.add(step::flat, raise_spellpower);
}
