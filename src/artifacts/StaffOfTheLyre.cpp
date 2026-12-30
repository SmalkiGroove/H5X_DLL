#include "pch.h"
#include "events/Events.h"

// Staff of the Lyre: every 4 victories while worn, +1 to the lowest primary attribute

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_STAFF_OF_THE_LYRE)) return;
	int victories = hero.saved("staff_lyre") + 1;
	hero.save("staff_lyre", victories);
	if (victories % 4 == 0) hero.add_stat(hero.lowest_stat(), 1);
}

ARTIFACT(StaffOfTheLyre) {
	events::on_after_combat(when::artifact, after_combat);
}
