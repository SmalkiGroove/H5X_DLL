#pragma once

#include "events/Stats.h"
#include "types/Spells.h"

// The four element power perks: +3 spellpower and -10% mana cost for the spells of their element

inline void element_power_spellpower(SpellPowerBonus& stat, int element, int perk) {
	if (get_spell_element((int*)stat.spell) != element || !stat.hero->has_perk(perk)) return;
	stat.add(3);
	notify_skill_buff(stat.notify_context, 1, perk, 0, 0);
}

// cost x 0.9, with the x87 instructions of the original code (same rounding at the game's FPU precision)
inline int ninety_percent(int cost) {
	int result;
	__asm {
		fild dword ptr [cost]
		fmul dword ptr [constf_0_9]
		fistp dword ptr [result]
	}
	return result;
}

inline void element_power_mana(ManaCost& stat, int element, int perk) {
	if (get_spell_element(stat.spell) == element && stat.hero->skill_mastery(perk)) stat.cost = ninety_percent(stat.cost);
}
