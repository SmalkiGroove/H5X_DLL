#include "pch.h"
#include "events/Events.h"

// Fortune Band of the Saint: every 20 victories while worn, +1 Luck for good

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_FORTUNE_BAND_OF_THE_SAINT)) return;
	int victories = hero.saved("fortune_band") + 1;
	hero.save("fortune_band", victories);
	if (victories % 20 == 0) hero.add_luck(1);
}

ARTIFACT(FortuneBandOfTheSaint) {
	events::on_after_combat(when::artifact, after_combat);
}
