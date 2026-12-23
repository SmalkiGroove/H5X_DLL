#include "pch.h"
#include "skills/ElementPower.h"

// EarthPower: +3 spellpower and -10% mana cost for earth spells (ElementPower.h)

static void spellpower(SpellPowerBonus& stat) { element_power_spellpower(stat, ELEMENT_EARTH, PERK_EARTH_POWER); }
static void mana_cost(ManaCost& stat) { element_power_mana(stat, ELEMENT_EARTH, PERK_EARTH_POWER); }

SKILL(EarthPower) {
	stats::spell_power_bonus.add(step::flat, spellpower);
	stats::hero_mana_cost.add(mana_step::element_perk, mana_cost);
}
