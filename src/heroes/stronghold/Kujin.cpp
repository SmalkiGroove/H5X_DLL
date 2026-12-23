#include "pch.h"
#include "events/Stats.h"
#include "types/HeroSpecs.h"

// Shaman Matriarch (Researcher): the caster creatures of the hero have twice their mana and spellpower

static void casters(HeroRule& rule) {
	if (rule.hero->has_spec(HERO_SPEC_RESEARCHER)) rule.value = true;
}

HERO(Kujin) {
	stats::casters_doubled.add(step::rule, casters);
}
