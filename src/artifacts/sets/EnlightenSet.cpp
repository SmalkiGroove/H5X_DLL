#include "pch.h"
#include "events/Events.h"

// Enlightenment set (20), 4 pieces: +2 to the lowest primary attribute at each level up

static void level_up(MapHero& hero) {
	if (hero.hero->artifact_set_count(ARTIFACT_SET_ENLIGHTEN) >= 4) hero.add_stat(hero.lowest_stat(), 2);
}

ARTIFACT_SET(EnlightenSet) {
	events::on_level_up(when::artifact, level_up);
}
