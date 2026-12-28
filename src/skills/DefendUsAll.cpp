#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"

// Defend Us All: at the start of each week a Goblin of the army leaves and brings 10 Warriors and 1 Slayer (the +2 Defense
// is the game's own grant)

static void weekly(MapHero& hero) {
	if (hero.skill(PERK_DEFEND_US_ALL) == 0) return;
	int goblin = hero.army_creature_of(CREATURE_GOBLIN);
	if (!goblin) return;
	hero.remove_creatures(goblin, 1);
	hero.add_creatures(CREATURE_ORC_WARRIOR, 10);
	hero.add_creatures(CREATURE_ORCCHIEF_BUTCHER, 1);
}

SKILL(DefendUsAll) {
	events::on_new_week(when::skill, weekly);
}
