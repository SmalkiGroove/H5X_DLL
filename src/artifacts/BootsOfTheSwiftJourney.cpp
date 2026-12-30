#include "pch.h"
#include "events/Events.h"

// Boots of the Swift Journey: the first time of a day the hero runs out of movement points, 1000 of them come back, unless
// the hero fought that day

static const char* const used_day = "swift_boots_day";
static const char* const fought_day = "fought_day";
static const int step_cost = 100;            // with less than this, no step can be taken

static int today(MapHero& hero) {
	return hero.world->days_passed() + 1;
}

static void walked(MapHero& hero) {
	if (hero.hero->move_points() >= step_cost || !hero.hero->has_artifact(ARTIFACT_BOOTS_OF_THE_SWIFT_JOURNEY)) return;
	if (hero.saved(used_day) == today(hero) || hero.saved(fought_day) == today(hero)) return;
	hero.save(used_day, today(hero));
	hero.add_move_points(1000);
}

static void after_combat(MapHero& hero, const events::CombatEnd&) {
	hero.save(fought_day, today(hero));
}

ARTIFACT(BootsOfTheSwiftJourney) {
	events::on_step(when::artifact, walked);
	events::on_after_combat(when::artifact, after_combat);
}
