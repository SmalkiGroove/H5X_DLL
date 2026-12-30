#include "pch.h"
#include "events/Events.h"

// Eldena set (23): at each level up, creatures of the hero's faction join the army, twice as many each month: 10 of tier 1
// (Red Scarf), 8 of tier 2 (Red Coat), 6 of tier 3 (Circlet), and with 3 pieces 4 of tier 4 and 2 of tier 5

static void join(MapHero& hero, int tier, int first_month) {
	int month = (hero.week() - 1) / 4;
	hero.add_creatures(faction_creature(hero_faction(hero.hero), tier), first_month << (month > 16 ? 16 : month));
}

static void level_up(MapHero& hero) {
	if (hero.hero->has_artifact(ARTIFACT_ELDENAS_RED_SCARF)) join(hero, 1, 10);
	if (hero.hero->has_artifact(ARTIFACT_ELDENAS_RED_COAT)) join(hero, 2, 8);
	if (hero.hero->has_artifact(ARTIFACT_ELDENAS_CIRCLET)) join(hero, 3, 6);
	if (hero.hero->artifact_set_count(ARTIFACT_SET_ELDENA) >= 3) {
		join(hero, 4, 4);
		join(hero, 5, 2);
	}
}

ARTIFACT_SET(EldenaSet) {
	events::on_level_up(when::artifact, level_up);
}
