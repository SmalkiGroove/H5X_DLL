#include "pch.h"
#include "events/Events.h"

// Moon set (34), 4 pieces: each level up brings one level more, free. The free level is granted as the experience of the
// level after those already reached; "owed" counts the free levels still to come, taken as the last ones of the queue.

static const char* const owed_key = "moon_levels";

static void level_up(MapHero& hero) {
	int owed = hero.saved(owed_key);
	if (owed > 0 && hero.pending_levels() < owed) {      // this level is a free one
		hero.save(owed_key, owed - 1);
		return;
	}
	if (hero.hero->artifact_set_count(ARTIFACT_SET_MOON) < 4) return;
	int experience = hero.experience_for_another_level();
	if (experience <= 0) return;
	hero.save(owed_key, owed + 1);
	hero.hero->add_experience(experience, (int*)hero.world);
}

ARTIFACT_SET(MoonSet) {
	events::on_level_up(when::answer, level_up);
}
