#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (101) Crown of the Frost Lord: -50% mana for frost spells

static void mana_cost(ManaCost& stat) {
	if (get_spell_element(stat.spell) == ELEMENT_WATER && stat.hero->has_artifact(ARTIFACT_CROWN_OF_THE_FROST_LORD))
		stat.cost = at_least_one(stat.cost / 2);
}

ARTIFACT(CrownOfTheFrostLord) {
	stats::hero_mana_cost.add(mana_step::element_artifact, mana_cost);
}
