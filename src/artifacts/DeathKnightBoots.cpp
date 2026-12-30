#include "pch.h"
#include "events/Events.h"

// Death Knight Boots: after a victory, movement points and experience worth a tenth of the defeated army

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_DEATH_KNIGHT_BOOTS)) return;
	int value = losses_value(combat.enemy) / 10;
	if (value <= 0) return;
	hero.add_move_points(value);
	hero.add_experience(value);
}

ARTIFACT(DeathKnightBoots) {
	events::on_after_combat(when::artifact, after_combat);
}
