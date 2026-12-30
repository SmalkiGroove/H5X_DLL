#include "pch.h"
#include "events/Events.h"

// Ring of the Unrepentant: +1 mana for each creature lost in a victory

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_RING_OF_THE_UNREPENTANT)) return;
	int lost = 0;
	for (const CombatResultStack& stack : combat.own) {
		if (stack.died > 0) lost += stack.died;
	}
	if (lost > 0) hero.add_mana(lost);
}

ARTIFACT(RingOfTheUnrepentant) {
	events::on_after_combat(when::artifact, after_combat);
}
