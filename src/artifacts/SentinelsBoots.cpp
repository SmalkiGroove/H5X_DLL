#include "pch.h"
#include "events/Events.h"

// Sentinel's Boots: after a victory without a loss, +2 Morale until the next battle and 500 movement points

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_SENTINELS_BOOTS)) return;
	for (const CombatResultStack& stack : combat.own) {
		if (stack.died > 0) return;
	}
	hero.give_battle_bonus(BONUS_MORALE, 2);
	hero.add_move_points(500);
}

ARTIFACT(SentinelsBoots) {
	events::on_after_combat(when::artifact, after_combat);
}
