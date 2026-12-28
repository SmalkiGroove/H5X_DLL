#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// Elemental Focus: +1 Spellpower; the hero gets 10% of the ATB bar back after casting an elemental spell

static void cast_atb(CastAtb& stat) {
	if (get_spell_element((int*)stat.spell) != ELEMENT_NONE && stat.hero->skill_mastery(PERK_ELEMENTAL_FOCUS) != 0) stat.atb += 0.1f;
}

static void raise_spellpower(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_ELEMENTAL_FOCUS) > 0) stat.value += 1;
}

SKILL(ElementalFocus) {
	stats::primary_spellpower.add(step::flat, raise_spellpower);
	stats::hero_cast_atb.add(step::flat + 1, cast_atb);
}
