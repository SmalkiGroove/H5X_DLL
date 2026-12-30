#include "pch.h"
#include "events/Events.h"

// Horn of Plenty: once in a while (1 day in 11), up to 10 of each resource but gold (the daily resource is the game's own)

static void daily(MapHero& hero, events::Income& income) {
	// The income of a map start is only shown, not paid
	if (hero.world->days_passed() == 0 || !hero.hero->has_artifact(ARTIFACT_HORN_OF_PLENTY)) return;
	if (hero.random(11) != 0) return;
	for (int resource = RESOURCE_WOOD; resource <= RESOURCE_GEM; resource++)
		income.add((Resource)resource, hero.random(11));
}

ARTIFACT(HornOfPlenty) {
	events::on_income(when::artifact, daily);
}
