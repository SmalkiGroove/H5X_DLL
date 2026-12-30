#include "pch.h"
#include "events/Events.h"

// Sacred Seed: 0 to 3 wood each day, and sometimes 1000 experience

static void daily_wood(MapHero& hero, events::Income& income) {
	// The income of a map start is only shown, not paid
	if (hero.world->days_passed() == 0 || !hero.hero->has_artifact(ARTIFACT_SACRED_SEED)) return;
	income.add(RESOURCE_WOOD, hero.random(4));
}

static void daily_experience(MapHero& hero) {
	if (hero.hero->has_artifact(ARTIFACT_SACRED_SEED) && hero.random(21) < 5) hero.add_experience(1000);
}

ARTIFACT(SacredSeed) {
	events::on_income(when::artifact, daily_wood);
	events::on_new_day(when::artifact, daily_experience);
}
