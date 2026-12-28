#include "pch.h"
#include "events/Events.h"

// Lung Workout: +1 mana per hero level each day, up to the maximum

static void daily(MapHero& hero) {
	if (hero.skill(PERK_LUNG_WORKOUT) > 0) hero.add_mana(hero.level());
}

SKILL(LungWorkout) {
	events::on_new_day(when::skill, daily);
}
