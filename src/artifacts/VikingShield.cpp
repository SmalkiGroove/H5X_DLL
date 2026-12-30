#include "pch.h"
#include "events/Events.h"

// Viking Shield: after a victory, wood and ore from the defeated army's value (0.16% of it in all, split at random)

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_VIKING_SHIELD)) return;
	int value = losses_value(combat.enemy);
	int split = hero.random(5);
	hero.add_resource(RESOURCE_WOOD, (4 * split * value + 9999) / 10000);
	hero.add_resource(RESOURCE_ORE, (4 * (4 - split) * value + 9999) / 10000);
}

ARTIFACT(VikingShield) {
	events::on_after_combat(when::artifact, after_combat);
}
