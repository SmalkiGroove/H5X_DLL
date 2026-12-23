#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (50) Celestial Justicar Helmet: immune to Forgetfulness and Berserk, on top of its vanilla Blind

static void immunity(SpellImmunity& rule) {
	rule.by_artifact(SPELL_FORGETFULNESS, ARTIFACT_CELESTIAL_JUSTICAR_HELMET);
	rule.by_artifact(SPELL_BERSERK, ARTIFACT_CELESTIAL_JUSTICAR_HELMET);
}

ARTIFACT(CelestialJusticarHelmet) {
	stats::spell_immunity.add(step::rule, immunity);
}
