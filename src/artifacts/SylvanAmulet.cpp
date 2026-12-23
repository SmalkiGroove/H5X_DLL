#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (140) Sylvan Amulet: -3 mana for nature spells

static void mana_cost(ManaCost& stat) {
	if (get_spell_school(stat.spell) == SPELL_SCHOOL_NATURAL && stat.hero->has_artifact(ARTIFACT_SYLVAN_AMULET))
		stat.cost = at_least_one(stat.cost - 3);
}

ARTIFACT(SylvanAmulet) {
	stats::hero_mana_cost.add(mana_step::school, mana_cost);
}
