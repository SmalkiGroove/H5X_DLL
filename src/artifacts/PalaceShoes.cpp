#include "pch.h"
#include "events/Events.h"

// Palace Shoes: after a victory, random bonuses until the next battle (one or two of +1 Luck, +1 Morale, +3 Attack,
// +3 Defense, +6% health, +2 Initiative, +1 Speed)

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || !hero.hero->has_artifact(ARTIFACT_PALACE_SHOES)) return;
	static const int values[] = { 1, 1, 3, 3, 6, 2, 1 };    // in the order of BattleBonus
	int roll = hero.random(14);
	for (int bonus = BONUS_LUCK; bonus <= BONUS_SPEED; bonus++) {
		if (roll % 7 == bonus || 2 * roll % 7 == bonus) hero.give_battle_bonus((BattleBonus)bonus, values[bonus]);
	}
}

ARTIFACT(PalaceShoes) {
	events::on_after_combat(when::artifact, after_combat);
}
