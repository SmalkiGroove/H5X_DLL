#include "pch.h"
#include "events/Events.h"

// Endless Pouch of Gold: two of them at the start of a day merge into the Endless Sack of Gold (one of them worn; the daily
// gold is the game's own)

static void merge(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_ENDLESS_POUCH_OF_GOLD)
		|| hero.artifact_count(ARTIFACT_ENDLESS_POUCH_OF_GOLD) < 2) return;
	hero.remove_artifact(ARTIFACT_ENDLESS_POUCH_OF_GOLD);
	hero.remove_artifact(ARTIFACT_ENDLESS_POUCH_OF_GOLD);
	hero.give_artifact(ARTIFACT_ENDLESS_SACK_OF_GOLD);
}

ARTIFACT(EndlessPouchOfGold) {
	events::on_new_day(when::artifact, merge);
}
