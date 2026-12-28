#include "pch.h"
#include "events/Stats.h"

// Lord of the Undead: +3 Spellpower (the +3 Knowledge is the game's grant, LearnGrants.cpp)

static void raise_spellpower(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_LORD_OF_UNDEAD) > 0) stat.value += 3;
}

SKILL(LordOfTheUndead) {
	stats::primary_spellpower.add(step::flat, raise_spellpower);
}
