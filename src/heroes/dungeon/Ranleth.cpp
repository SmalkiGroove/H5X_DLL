#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Stats.h"
#include "skills/PerLevelStat.h"

// Ranleth. Enlightened: the Knowledge of the Learning skill is doubled (its experience: HeroSpecEnlightened.cpp),
// Intelligence gives 6 Knowledge instead of 4 and Exaltation 6 Spellpower instead of 4.

static void knowledge(HeroStat& stat) {
	if (!stat.hero->has_spec(HERO_SPEC_DARK_ACOLYTE)) return;
	stat.value += per_level_bonus(stat.hero, SKILL_LEARNING);
	if (stat.hero->skill_mastery(PERK_INTELLIGENCE) > 0) stat.value += 2;
}

static void spellpower(HeroStat& stat) {
	if (stat.hero->has_spec(HERO_SPEC_DARK_ACOLYTE) && stat.hero->skill_mastery(PERK_EXALTATION) > 0) stat.value += 2;
}

HERO(Ranleth) {
	stats::primary_knowledge.add(step::flat, knowledge);
	stats::primary_spellpower.add(step::flat, spellpower);
}
