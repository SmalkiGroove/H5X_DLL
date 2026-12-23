#include "pch.h"
#include "events/Stats.h"

// (126) Codex of the Saint: the hero gets 15% of the ATB bar back after casting a spell

static void cast_atb(CastAtb& stat) {
	if (stat.hero->has_artifact(ARTIFACT_CODEX_OF_THE_SAINT)) stat.atb += 0.15f;
}

ARTIFACT(CodexOfTheSaint) {
	stats::hero_cast_atb.add(step::flat, cast_atb);
}
