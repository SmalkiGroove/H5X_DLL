#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (165) Shantiri Breastplate: immune to Earthquake

static void immunity(SpellImmunity& rule) {
	rule.by_artifact(SPELL_EARTHQUAKE, ARTIFACT_SHANTIRI_BREASTPLATE);
}

ARTIFACT(ShantiriBreastplate) {
	stats::spell_immunity.add(step::rule, immunity);
}
