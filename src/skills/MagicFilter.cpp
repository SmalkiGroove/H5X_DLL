#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// Magic Filter: each unit of the hero has +80% resistance to one element, derived from the unit pointer

static void resistance(ElementalResisted& stat) {
	if (!stat.target || stat.hero->skill_mastery(PERK_MAGIC_FILTER) == 0) return;
	int filtered_element = (((unsigned)stat.target >> 8) & 0x3) + 1;
	if (filtered_element == get_spell_element((int*)stat.spell)) *stat.resisted *= 0.2f;
}

SKILL(MagicFilter) {
	stats::elemental_resisted.add(step::percent + 1, resistance);
}
