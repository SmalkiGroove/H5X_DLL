#include "pch.h"
#include "events/Events.h"

// Fortune Pickaxe: 0 to 3 ore each day, and sometimes a crystal or a gem

static void daily(MapHero& hero, events::Income& income) {
	// The income of a map start is only shown, not paid
	if (hero.world->days_passed() == 0 || !hero.hero->has_artifact(ARTIFACT_FORTUNE_PICKAXE)) return;
	int roll = hero.random(21);
	income.add(RESOURCE_ORE, roll % 4);
	if (roll % 3 == 0) income.add(roll > 10 ? RESOURCE_GEM : RESOURCE_CRYSTAL, 1);
}

ARTIFACT(FortunePickaxe) {
	events::on_income(when::artifact, daily);
}
