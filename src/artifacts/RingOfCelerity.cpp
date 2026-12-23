#include "pch.h"
#include "events/Stats.h"

// (107) Ring of Celerity: +2 initiative to the hero.

static void change_initiative(HeroInitiative& stat) {
	if (stat.hero->has_artifact(ARTIFACT_RING_OF_CELERITY)) stat.value += 2.0f;
}

ARTIFACT(RingOfCelerity) {
	stats::hero_initiative.add(step::flat, change_initiative);
}
