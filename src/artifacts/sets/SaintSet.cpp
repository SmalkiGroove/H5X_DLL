#include "pch.h"
#include "events/Events.h"

// Saint set (30): after a victory, half of the creatures lost come back (4 pieces), all of them (6 pieces)

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	int pieces = hero.hero->artifact_set_count(ARTIFACT_SET_SAINT);
	if (!combat.won || pieces < 4) return;
	for (const CombatResultStack& stack : combat.own) {
		if (stack.died > 0) hero.add_exact_creatures(stack.creature, pieces >= 6 ? stack.died : stack.died / 2);
	}
}

ARTIFACT_SET(SaintSet) {
	events::on_after_combat(when::artifact, after_combat);
}
