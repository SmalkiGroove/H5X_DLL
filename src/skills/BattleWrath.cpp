#include "pch.h"
#include "events/Events.h"

// Battle Wrath: after losing creatures in a battle, the army gains +2 Attack and Initiative for the next one

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.skill(PERK_BATTLE_WRATH) == 0) return;
	for (const CombatResultStack& stack : combat.own) {
		if (stack.died <= 0) continue;
		hero.give_battle_bonus(BONUS_ATTACK, 2);
		hero.give_battle_bonus(BONUS_INITIATIVE, 2);
		return;
	}
}

SKILL(BattleWrath) {
	events::on_after_combat(when::skill, after_combat);
}
