#include "pch.h"
#include "skills/ElementPower.h"

// ThunderPower: +3 spellpower and -10% mana cost for lightning spells (ElementPower.h)

static void spellpower(SpellPowerBonus& stat) { element_power_spellpower(stat, ELEMENT_AIR, PERK_THUNDER_POWER); }
static void mana_cost(ManaCost& stat) { element_power_mana(stat, ELEMENT_AIR, PERK_THUNDER_POWER); }

SKILL(ThunderPower) {
	stats::spell_power_bonus.add(step::flat, spellpower);
	stats::hero_mana_cost.add(mana_step::element_perk, mana_cost);
}
