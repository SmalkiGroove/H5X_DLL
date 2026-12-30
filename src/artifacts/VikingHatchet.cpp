#include "pch.h"
#include "events/Events.h"

// Viking Hatchet: after a victory, gold worth 4% of the defeated army's value

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_VIKING_HATCHET)) return;
	hero.add_resource(RESOURCE_GOLD, (losses_value(combat.enemy) * 4 + 50) / 100);
}

ARTIFACT(VikingHatchet) {
	events::on_after_combat(when::artifact, after_combat);
}
