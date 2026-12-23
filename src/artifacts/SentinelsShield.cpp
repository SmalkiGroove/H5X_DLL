#include "pch.h"
#include "events/Stats.h"

// (122) Sentinel's Shield: -10% ranged damage taken

static void damage(DamageFactor& stat) {
	if (stat.hero->has_artifact(ARTIFACT_SENTINELS_SHIELD)) stat.value *= 0.9f;
}

ARTIFACT(SentinelsShield) {
	stats::ranged_damage_taken.add(step::percent, damage);
}
