#include "pch.h"
#include "events/Events.h"

// Vizir set (25), 4 pieces: after defeating a neutral army, an artifact whose class follows the army's value: none below
// 1000, then minor, major from 10000, relic from 100000

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !combat.enemy.neutral() || hero.hero->artifact_set_count(ARTIFACT_SET_VIZIR) < 4) return;
	int value = losses_value(combat.enemy);
	if (value < 1000) return;
	hero.give_random_artifact(value >= 100000 ? ARTIFACT_RELIC : value >= 10000 ? ARTIFACT_MAJOR : ARTIFACT_MINOR);
}

ARTIFACT_SET(VizirSet) {
	events::on_after_combat(when::artifact, after_combat);
}
