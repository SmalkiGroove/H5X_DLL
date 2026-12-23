#include "pch.h"
#include "events/Stats.h"

// (201 / 202 / 203) The three Artificier artifacts: +5% initiative each to the hero and its creatures (+0.5 for the hero).

static int artificier_count(IHero* hero) {
	return hero->has_artifact(ARTIFACT_ARTIFICIER_1) + hero->has_artifact(ARTIFACT_ARTIFICIER_2)
		+ hero->has_artifact(ARTIFACT_ARTIFICIER_3);
}

static void raise_creature_initiative(HeroStat& stat) {
	stat.value += 5 * artificier_count(stat.hero);
}

static void raise_hero_initiative(HeroInitiative& stat) {
	stat.value += 0.5f * artificier_count(stat.hero);
}

ARTIFACT(Artificier) {
	stats::creature_initiative_percent.add(step::percent, raise_creature_initiative);
	stats::hero_initiative.add(step::flat, raise_hero_initiative);
}
