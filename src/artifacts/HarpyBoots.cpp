#include "pch.h"
#include "events/Stats.h"

// (157) Harpy Boots: +1 speed and initiative to the hero's creatures.

static void raise_speed(HeroStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_HARPY_BOOTS)) stat.value += 1;
}

static void raise_initiative(HeroRate& stat) {
	if (stat.hero->has_artifact(ARTIFACT_HARPY_BOOTS)) stat.value += 1.0f;
}

ARTIFACT(HarpyBoots) {
	stats::creature_speed.add(step::flat, raise_speed);
	stats::creature_initiative.add(step::flat, raise_initiative);
}
