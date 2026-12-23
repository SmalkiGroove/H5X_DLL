#include "pch.h"
#include "events/Stats.h"

// (129) Avenger Bow: +10% ranged damage

static void damage(DamageFactor& stat) {
	if (stat.hero->has_artifact(ARTIFACT_AVENGER_BOW)) stat.value *= 1.1f;
}

ARTIFACT(AvengerBow) {
	stats::ranged_damage.add(step::percent, damage);
}
