#include "pch.h"
#include "events/Events.h"

// Pendant of the Lyre: every 4 victories while worn, 1000 experience and 1% of the hero's

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_PENDANT_OF_THE_LYRE)) return;
	int victories = hero.saved("pendant_lyre") + 1;
	hero.save("pendant_lyre", victories);
	if (victories % 4 == 0) hero.add_experience(1000 + hero.hero->experience() / 100);
}

ARTIFACT(PendantOfTheLyre) {
	events::on_after_combat(when::artifact, after_combat);
}
