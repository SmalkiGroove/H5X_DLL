#include "pch.h"
#include "events/Stats.h"

// (198) Shield of the Dwarven Kings: -30% ranged damage taken

static void damage(DamageFactor& stat) {
	if (stat.hero->has_artifact(ARTIFACT_SHIELD_OF_THE_DWARVEN_KINGS)) stat.value *= 0.7f;
}

ARTIFACT(ShieldOfTheDwarvenKings) {
	stats::ranged_damage_taken.add(step::percent + 2, damage);
}
