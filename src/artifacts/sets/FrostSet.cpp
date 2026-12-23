#include "pch.h"
#include "types/Abilities.h"
#include "types/Artifacts.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "events/Stats.h"

// FROST ARTIFACT SET (21)
// 4: ice spells (ELEMENT_WATER) cast by the hero's side are never resisted by enemy units: no resistance roll, no spell
//    proof / resistance multiplier at all, like the Inferno set for fire (stats::resistance_bypass). Immunities
//    still apply.
// 4: enemy creatures start the combat Frozen: buff 0xC9 with the duration of the ice spells' freeze (Master of Ice
//    effect, func_CheckIceSpellFreeze 0x004E6600: DefaultStats +0x7A4 turns). Creatures immune to magic or to water
//    are spared. Applied before the other effects of the combat start on a creature.
// No patch of its own.

static const int frozen_buff = 0xC9;
static const int frost_freeze_turns = 0x7A4;   // DefaultStats float, turns
static const int combat_start_time = 10000;    // time of the combat start effects (rage, ATB queue)

static int frost_pieces(IHero* hero) {
	return hero ? hero->artifact_set_count(ARTIFACT_SET_FROST) : 0;
}

static void never_resisted(ResistanceBypass& rule) {
	if (get_spell_element((int*)rule.spell) != ELEMENT_WATER) return;
	IHero* hero = owner_hero(rule.caster);
	if (frost_pieces(hero) < 4) return;
	if (owner_hero(rule.target) != hero) rule.bypassed = true;  // enemy units only (neutrals have no hero)
}

static void starting_freeze(ICombatUnit* unit) {
	// enemy side (vtable +0x10) -> its NWorld::ICombatHero (vtable +0x0C)
	ICombatHero* enemy = combat_creature_detail::combat_hero_from_outer(combat_creature_detail::side_combat_hero(unit->enemy_side()));
	if (!enemy || !enemy->hero()) return;
	IHero* hero = enemy->hero();
	if (frost_pieces(hero) < 4) return;
	if (unit->has_ability(ABILITY_IMMUNITY_TO_MAGIC) || unit->has_ability(ABILITY_IMMUNITY_TO_WATER)) return;

	int duration = (int)(turn_duration() * *(float*)((char*)get_defaultstats() + frost_freeze_turns));
	// Same call as func_CheckIceSpellFreeze: (buff, duration, 0, caster level, spellpower, time, caster)
	unit->add_timed_effect(frozen_buff, duration, 0, enemy->hero_level(), hero->spellpower(), combat_start_time, enemy);
}

ARTIFACT_SET(FrostSet) {
	stats::resistance_bypass.add(step::rule, never_resisted);
	events::on_unit_setup(when::passive - 10, starting_freeze);
}
