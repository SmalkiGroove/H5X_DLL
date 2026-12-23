#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (172) Sanctuary's Crown: immune to Hypnotize

static void immunity(SpellImmunity& rule) {
	rule.by_artifact(SPELL_HYPNOTIZE, ARTIFACT_SANCTUARYS_CROWN);
}

ARTIFACT(SanctuarysCrown) {
	stats::spell_immunity.add(step::rule, immunity);
}
