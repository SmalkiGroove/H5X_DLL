#include "pch.h"
#include "events/Events.h"

// Magister's Sandals: +1 Knowledge at the start of each week

static void weekly(MapHero& hero) {
	if (hero.hero->has_artifact(ARTIFACT_MAGISTERS_SANDALS)) hero.add_stat(PRIMARY_KNOWLEDGE, 1);
}

ARTIFACT(MagistersSandals) {
	events::on_new_week(when::artifact, weekly);
}
