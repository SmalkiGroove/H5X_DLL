#include "pch.h"
#include "events/Events.h"

// Robe of the Magister: experience each day from the hero's Knowledge (150 per point), and half of it to the player's
// other heroes

static void daily(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_ROBE_OF_THE_MAGISTER)) return;
	IPlayer* owner = hero.player();
	if (!owner) return;
	int shared = 75 * hero.hero->knowledge();
	hero.add_experience(2 * shared);
	for (IHero* other : heroes_of(owner)) {
		if (other == hero.hero) continue;
		MapHero student = { other, hero.world };
		student.add_experience(shared);
	}
}

ARTIFACT(RobeOfTheMagister) {
	events::on_new_day(when::artifact, daily);
}
