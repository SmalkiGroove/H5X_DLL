#include "pch.h"
#include "events/Stats.h"

// (133) Celestial Justicar Shield: -50% ranged damage taken

static void damage(DamageFactor& stat) {
	if (stat.hero->has_artifact(ARTIFACT_CELESTIAL_JUSTICAR_SHIELD)) stat.value *= 0.5f;
}

ARTIFACT(CelestialJusticarShield) {
	stats::ranged_damage_taken.add(step::percent + 1, damage);
}
