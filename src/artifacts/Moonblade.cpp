#include "pch.h"
#include "events/Stats.h"

// (58) Moonblade: +1 initiative to the hero.

static void change_initiative(HeroInitiative& stat) {
	if (stat.hero->has_artifact(ARTIFACT_MOONBLADE)) stat.value += 1.0f;
}

ARTIFACT(Moonblade) {
	stats::hero_initiative.add(step::flat, change_initiative);
}
