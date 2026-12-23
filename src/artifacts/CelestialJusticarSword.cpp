#include "pch.h"
#include "events/Stats.h"

// (22) Celestial Justicar Sword: +15% initiative to the hero's creatures (the game gave +20%, replaced in InitiativeHooks.cpp).

static void raise_initiative(HeroStat& stat) {
	if (stat.hero->has_artifact(ARTIFACT_CELESTIAL_JUSTICAR_SWORD)) stat.value += 15;
}

ARTIFACT(CelestialJusticarSword) {
	stats::creature_initiative_percent.add(step::percent, raise_initiative);
}
