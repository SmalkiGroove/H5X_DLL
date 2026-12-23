#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Vaniel (Tieru). Ring Leader: at the start of combat the smallest stack of unupgraded Druids is upgraded to Druids of the
// Council, who use Channeling and Mana Feed when they arrive. All Druids get 100% ATB after each turn of the hero.
// The specialization has no ID in the hero data: Vaniel by name.
// The upgrade is for the combat only: the army keeps its Druids, less those the Council loses.

static const TriggerVisual upgrade_visual = { nullptr, 0, nullptr };                   // the new creature is enough
static const TriggerVisual atb_visual = { nullptr, 0, nullptr, "GOOD_MORALE" };        // on the Druids
static const TriggerLog upgrade_log = { "/Text/Game/Heroes/Specializations/Preserve/Tieru/Name.txt",
	L"{target} joins the fight." };
static const TriggerLog atb_log = { "/Text/Game/Heroes/Specializations/Preserve/Tieru/Name.txt",
	L"{target} gets a full ATB." };

static void ring_of_the_council(Battle& battle, const HeroSide& own) {
	if (!is_hero_named(own.hero, "Vaniel")) return;
	ICombatUnit* druids = nullptr;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_DRUID)) {
		if (creature_type(unit) == CREATURE_DRUID && (!druids || unit->count() < druids->count())) druids = unit;
	}
	if (!druids) return;
	ICombatUnit* elder = upgrade_for_combat(battle, own.army, druids, CREATURE_DRUID_OF_THE_COUNCIL,
		"vaniel-council-" + std::to_string(own.side));
	if (!elder) return;
	combat_log(battle, upgrade_log, own.hero_unit, elder);
	combat_visual(battle, elder, upgrade_visual);
	use_ability(battle, elder, SPELL_ABILITY_POWER_FEED);
	if (own.hero_unit->current_mana() < own.hero_unit->max_mana()) use_ability(battle, elder, SPELL_ABILITY_MANA_FEED);
}

static void druids_next(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !is_hero_named(own.hero, "Vaniel")) return;
	for (ICombatUnit* druids : creature_stacks(own.army)) {
		if (creature_family(druids) != CREATURE_DRUID && creature_type(druids) != CREATURE_DRUID_OF_THE_COUNCIL) continue;
		combat_log(battle, atb_log, unit, druids);
		combat_visual(battle, druids, atb_visual);
		druids->set_atb(atb_full);
	}
}

HERO(Vaniel) {
	events::on_combat_start(when::specialization, ring_of_the_council);
	events::on_turn_end(when::specialization, druids_next);
}
