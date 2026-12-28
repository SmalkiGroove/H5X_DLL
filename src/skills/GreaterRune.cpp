#include "pch.h"
#include "events/Stats.h"

// Greater Rune: +1 Knowledge

static void raise_knowledge(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_GREATER_RUNE) > 0) stat.value += 1;
}

SKILL(GreaterRune) {
	stats::primary_knowledge.add(step::flat, raise_knowledge);
}
