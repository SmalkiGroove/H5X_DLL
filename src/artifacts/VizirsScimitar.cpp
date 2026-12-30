#include "pch.h"
#include "events/Events.h"

// Vizir's Scimitar: +10 recruits of tier 1 and 2 each week in the player's towns

static void weekly(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_VIZIRS_SCIMITAR)) return;
	// each town only takes the creatures of its own dwellings
	for (int faction = 3; faction <= 10; faction++) {
		hero.add_town_recruits(faction_creature(faction, 1), 10);
		hero.add_town_recruits(faction_creature(faction, 2), 10);
	}
}

ARTIFACT(VizirsScimitar) {
	events::on_new_week(when::artifact, weekly);
}
