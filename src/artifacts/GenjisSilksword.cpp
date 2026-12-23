#include "pch.h"
#include "events/Stats.h"

// (119) Genji's Silksword: 20% spell penetration

static void penetration(HeroRate& stat) {
	if (stat.hero->has_artifact(ARTIFACT_GENJIS_SILKSWORD)) stat.value *= 0.8f;
}

ARTIFACT(GenjisSilksword) {
	stats::resisted_part.add(step::percent, penetration);
}
