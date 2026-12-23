#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (180) Moonlight Band: immune to Unholy Word

static void immunity(SpellImmunity& rule) {
	rule.by_artifact(SPELL_UNHOLY_WORD, ARTIFACT_MOONLIGHT_BAND);
}

ARTIFACT(MoonlightBand) {
	stats::spell_immunity.add(step::rule, immunity);
}
