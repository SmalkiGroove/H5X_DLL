#include "pch.h"
#include "types/Abilities.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"
#include <set>

// Nadaur (Talanar). Elven Fury: casts Righteous Might on all sylvan creatures with the Spiteful ability at the start of
// combat, without mana. When an enemy creature stack dies, one of those stacks gets 100% ATB, each stack once per combat.
// Spiteful itself (Blade Dancers, Hunters and Druids) is granted by the game.

static const TriggerVisual cast_visual = { nullptr, 0, nullptr };                    // the spell is enough
static const TriggerVisual boost_visual = { nullptr, 0, nullptr, "GOOD_MORALE" };    // on the boosted stack
static const TriggerLog cast_log = { "/Text/Game/Heroes/Specializations/Preserve/Talanar/Name.txt",
	L"{target} is blessed with Righteous Might." };
static const TriggerLog boost_log = { "/Text/Game/Heroes/Specializations/Preserve/Talanar/Name.txt",
	L"{target} gets a full ATB." };

static PerCombat<std::set<ICombatUnit*>> boosted[2];      // by side: the stacks that had their boost

// The sylvan creatures that can be Spiteful: the three the specialization names, and the Treants who are by nature
static std::vector<ICombatUnit*> spiteful_stacks(ICombatArmy* army) {
	static const int families[] = { CREATURE_BLADE_JUGGLER, CREATURE_WOOD_ELF, CREATURE_DRUID, CREATURE_TREANT };
	std::vector<ICombatUnit*> stacks;
	for (ICombatUnit* unit : creature_stacks(army)) {
		int family = creature_family(unit);
		for (int sylvan : families) {
			if (family == sylvan && unit->has_ability(ABILITY_ENRAGED)) stacks.push_back(unit);
		}
	}
	return stacks;
}

static void righteous_might(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_ELVEN_FURY)) return;
	for (ICombatUnit* unit : spiteful_stacks(own.army)) {
		combat_log(battle, cast_log, own.hero_unit, unit);
		combat_visual(battle, unit, cast_visual);
		cast_free(battle, own.hero_unit, SPELL_BLOODLUST, unit);
	}
}

static void fury(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() == own.army || !is_creature(dead) || !own.hero->has_spec(HERO_SPEC_ELVEN_FURY)) return;
	for (ICombatUnit* unit : spiteful_stacks(own.army)) {
		if (!boosted[own.side].value.insert(unit).second) continue;
		combat_log(battle, boost_log, own.hero_unit, unit);
		combat_visual(battle, unit, boost_visual);
		unit->set_atb(atb_full);
		return;
	}
}

HERO(Nadaur) {
	events::on_combat_start(when::specialization, righteous_might);
	events::on_stack_death(when::specialization, fury);
}
