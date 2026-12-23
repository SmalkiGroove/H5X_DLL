#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (115) Cloak of the Saint: immune to Plague

static void immunity(SpellImmunity& rule) {
	rule.by_artifact(SPELL_PLAGUE, ARTIFACT_CLOAK_OF_THE_SAINT);
}

ARTIFACT(CloakOfTheSaint) {
	stats::spell_immunity.add(step::rule, immunity);
}
