#include "pch.h"
#include "events/Events.h"

// Spoils of War: every 10 victories, a random minor artifact. The gold and resources after each victory are the game's.

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.skill(PERK_SPOILS_OF_WAR) == 0) return;
	int victories = hero.saved("spoils") + 1;
	hero.save("spoils", victories);
	if (victories % 10 == 0) hero.give_random_artifact(ARTIFACT_MINOR);
}

SKILL(SpoilsOfWar) {
	events::on_after_combat(when::skill, after_combat);
}
