#include "pch.h"
#include "events/Stats.h"

// Refresh Rune: +1 Knowledge

static void raise_knowledge(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_REFRESH_RUNE) > 0) stat.value += 1;
}

SKILL(RefreshRune) {
	stats::primary_knowledge.add(step::flat, raise_knowledge);
}
