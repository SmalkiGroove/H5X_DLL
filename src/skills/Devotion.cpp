#include "pch.h"
#include "events/Events.h"

// Devotion: experience from the hero's own losses after a won battle, 5 x level x (2 ^ tier for each creature lost)

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.skill(PERK_DEVOTION) == 0) return;
	int value = losses_value(combat.own);
	if (value > 0) hero.add_experience(5 * hero.level() * value);
}

SKILL(Devotion) {
	events::on_after_combat(when::skill, after_combat);
}
