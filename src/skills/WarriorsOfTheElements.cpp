#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"
#include "skills/WarriorsOfTheElements.h"

// Warriors of the Magma / Sea / Sky / Mountain: at the start of each week, 10 + the week number elementals of the element
// join the army (the summoned element in combat: patches/ElementalWarriors.cpp)

void add_weekly_elementals(MapHero& hero) {
	static const struct { int perk; int creature; } warriors[] = {
		{ PERK_WARRIORS_OF_THE_MAGMA, CREATURE_FIRE_ELEMENTAL },
		{ PERK_WARRIORS_OF_THE_SEA, CREATURE_WATER_ELEMENTAL },
		{ PERK_WARRIORS_OF_THE_SKY, CREATURE_AIR_ELEMENTAL },
		{ PERK_WARRIORS_OF_THE_MOUNTAIN, CREATURE_EARTH_ELEMENTAL },
	};
	for (const auto& entry : warriors) {
		if (hero.skill(entry.perk) > 0) hero.add_creatures(entry.creature, 10 + hero.week());
	}
}

SKILL(WarriorsOfTheElements) {
	events::on_new_week(when::skill, add_weekly_elementals);
}
