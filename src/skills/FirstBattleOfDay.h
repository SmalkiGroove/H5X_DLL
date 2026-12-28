#pragma once

#include "events/Events.h"

// A bonus for the first combat of each day: given when the skill is learnt and at the start of a day, unless the previous
// one is still unused. The duel mode has its own version.
inline void ready_first_battle(MapHero& hero, int perk, const char* key, BattleBonus first, int first_value,
	BattleBonus second, int second_value) {
	if (duel_mode(hero.world) || hero.skill(perk) == 0 || hero.saved(key)) return;
	hero.save(key, 1);
	hero.give_battle_bonus(first, first_value);
	hero.give_battle_bonus(second, second_value);
}

// Whether the combat that just ended used it
inline bool used_first_battle(MapHero& hero, const char* key) {
	if (!hero.saved(key)) return false;
	hero.save(key, 0);
	return true;
}
