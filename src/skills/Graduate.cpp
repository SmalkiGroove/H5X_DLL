#include "pch.h"
#include "events/Stats.h"

// Graduate: +2 Knowledge (the extra level is the game's own grant)

static void raise_knowledge(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_GRADUATE) > 0) stat.value += 2;
}

SKILL(Graduate) {
	stats::primary_knowledge.add(step::flat, raise_knowledge);
}
