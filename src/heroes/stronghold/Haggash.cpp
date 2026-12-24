#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Haggash. Burning Blood: the hero gets a full ATB when a creature of the army gains a rage level. (The magic proof is not
// a combat effect of this file.)

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the hero
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Haggash/Name.txt",
	L"{target}'s rage drives {source} on." };

static PerCombat<std::map<ICombatUnit*, int>> rage_levels;     // of each stack, as last seen

// The level of the stacks not seen yet, before any action can change it
static void first_levels(Battle& battle, ICombatUnit* unit) {
	for (int side = 0; side < 2; side++) {
		for (ICombatUnit* stack : creature_stacks(battle.combat->army(side))) {
			if (!rage_levels.value.count(stack)) rage_levels.value[stack] = combat_stack_of(stack)->rage_level();
		}
	}
}

static void watch_rage(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_IMPREGNABLE)) return;
	ICombatUnit* angered = nullptr;
	for (ICombatUnit* stack : creature_stacks(own.army)) {
		int level = combat_stack_of(stack)->rage_level();
		auto known = rage_levels.value.find(stack);
		if (known != rage_levels.value.end() && level > known->second) angered = stack;
		rage_levels.value[stack] = level;
	}
	if (!angered || own.hero_unit->atb() >= atb_full) return;
	combat_log(battle, log_line, own.hero_unit, angered);
	combat_visual(battle, own.hero_unit, visual);
	own.hero_unit->set_atb(atb_full);
}

HERO(Haggash) {
	events::on_unit_turn(when::passive, first_levels);
	events::on_between_actions(when::specialization, watch_rage);
}
