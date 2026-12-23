#include "pch.h"
#include "events/Stats.h"

// (137) Chaos Shroud: 66% spell penetration

static void penetration(HeroRate& stat) {
	if (stat.hero->has_artifact(ARTIFACT_CHAOS_SHROUD)) stat.value *= 0.34f;
}

ARTIFACT(ChaosShroud) {
	stats::resisted_part.add(step::percent + 1, penetration);
}
