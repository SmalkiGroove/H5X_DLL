#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (151) Blazing Spellbook: -33% mana for fire spells

static void mana_cost(ManaCost& stat) {
	if (get_spell_element(stat.spell) == ELEMENT_FIRE && stat.hero->has_artifact(ARTIFACT_BLAZING_SPELLBOOK))
		stat.cost = at_least_one(((stat.cost * 5) >> 3) + (stat.cost >> 3));
}

ARTIFACT(BlazingSpellbook) {
	stats::hero_mana_cost.add(mana_step::element_artifact, mana_cost);
}
