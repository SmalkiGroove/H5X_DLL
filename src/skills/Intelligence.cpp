#include "pch.h"
#include "events/Stats.h"

// Intelligence: +4 Knowledge

static void raise_knowledge(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_INTELLIGENCE) > 0) stat.value += 4;
}

SKILL(Intelligence) {
	stats::primary_knowledge.add(step::flat, raise_knowledge);
}
