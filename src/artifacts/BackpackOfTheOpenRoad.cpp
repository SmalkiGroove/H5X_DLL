#include "pch.h"
#include "events/Events.h"

// Backpack of the Open Road: a level up restores the hero's movement points

static void level_up(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_BACKPACK_OF_THE_OPEN_ROAD)) return;
	int missing = hero.hero->max_move_points() - hero.hero->move_points();
	if (missing > 0) hero.add_move_points(missing);
}

ARTIFACT(BackpackOfTheOpenRoad) {
	events::on_level_up(when::artifact, level_up);
}
