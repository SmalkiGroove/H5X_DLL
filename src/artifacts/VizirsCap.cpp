#include "pch.h"
#include "events/Events.h"

// Vizir's Cap: +500 gold each week for each dwelling the player owns on the map

static void weekly(MapHero& hero, events::Income& income) {
	if (!income.new_week || !hero.hero->has_artifact(ARTIFACT_VIZIRS_CAP)) return;
	IPlayer* owner = hero.player();
	if (owner) income.add(RESOURCE_GOLD, 500 * owned_dwellings(hero.world, owner));
}

ARTIFACT(VizirsCap) {
	events::on_income(when::artifact, weekly);
}
