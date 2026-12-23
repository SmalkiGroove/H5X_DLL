#include "pch.h"
#include "events/Stats.h"

// (65) Ring of Caution: -2 initiative to the hero.

static void change_initiative(HeroInitiative& stat) {
	if (stat.hero->has_artifact(ARTIFACT_RING_OF_CAUTION)) stat.value -= 2.0f;
}

ARTIFACT(RingOfCaution) {
	stats::hero_initiative.add(step::flat, change_initiative);
}
