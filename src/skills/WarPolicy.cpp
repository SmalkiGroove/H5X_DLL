#include "pch.h"
#include "events/Events.h"

// War Policy: 20% of the creatures of the hero's faction lost in a won battle are added for recruitment in the player's
// towns (the base creature of each family, where its dwelling is built)

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.skill(PERK_WAR_POLICY) == 0) return;
	int faction = hero_faction(hero.hero);
	std::map<int, int> losses;
	for (const CombatResultStack& stack : combat.own) {
		if (stack.died > 0 && creature_faction(stack.creature) == faction) losses[base_creature(stack.creature)] += stack.died;
	}
	for (const auto& loss : losses) hero.add_town_recruits(loss.first, loss.second * 20 / 100);
}

SKILL(WarPolicy) {
	events::on_after_combat(when::skill, after_combat);
}
