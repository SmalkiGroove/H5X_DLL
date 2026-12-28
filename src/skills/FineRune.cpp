#include "pch.h"
#include "events/Stats.h"

// Fine Rune: +1 Knowledge

static void raise_knowledge(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_FINE_RUNE) > 0) stat.value += 1;
}

SKILL(FineRune) {
	stats::primary_knowledge.add(step::flat, raise_knowledge);
}
