#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"

// Herald of Death: 1 gold per day for each Skeleton of the army (the joining neutrals turned into undead are still in the
// mod's script)

static void daily(MapHero& hero, events::Income& income) {
	if (hero.skill(PERK_HERALD_OF_DEATH) == 0) return;
	int skeletons = hero.creature_count(CREATURE_SKELETON) + hero.creature_count(CREATURE_SKELETON_ARCHER)
		+ hero.creature_count(CREATURE_SKELETON_WARRIOR);
	income.add(RESOURCE_GOLD, skeletons);
}

SKILL(HeraldOfDeath) {
	events::on_income(when::skill, daily);
}
