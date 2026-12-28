#include "pch.h"
#include "events/Events.h"

// Geology: +1 ore each day (the richer finds on the map are the game's own rule)

static void daily(MapHero& hero, events::Income& income) {
	if (hero.skill(PERK_GEOLOGY) > 0) income.add(RESOURCE_ORE, 1);
}

SKILL(Geology) {
	events::on_income(when::skill, daily);
}
