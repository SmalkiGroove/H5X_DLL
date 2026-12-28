#include "pch.h"
#include "events/Events.h"

// Tale Tellers: the player's other heroes gain experience from the hero's victories, 67% of (2 ^ tier for each enemy
// creature killed)

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.skill(PERK_TALETELLERS) == 0) return;
	int experience = losses_value(combat.enemy) * 67 / 100;
	IPlayer* player = hero.player();
	if (experience <= 0 || !player) return;
	for (IHero* other : heroes_of(player)) {
		if (other == hero.hero) continue;
		MapHero listener = { other, hero.world };
		listener.add_experience(experience);
	}
}

SKILL(TaleTellers) {
	events::on_after_combat(when::skill, after_combat);
}
