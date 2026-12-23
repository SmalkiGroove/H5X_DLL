#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (154) Deadwood Staff: -1 mana for dark magic spells

static void mana_cost(ManaCost& stat) {
	if (get_spell_school(stat.spell) == SPELL_SCHOOL_DARK && stat.hero->has_artifact(ARTIFACT_DEADWOOD_STAFF))
		stat.cost = at_least_one(stat.cost - 1);
}

ARTIFACT(DeadwoodStaff) {
	stats::hero_mana_cost.add(mana_step::school, mana_cost);
}
