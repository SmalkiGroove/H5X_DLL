#include "pch.h"
#include "types/Creatures.h"
#include "artifacts/sets/DragonSet.h"
#include "combat/CombatFeedback.h"

// Raelag. The Dragon set adds a permanent dungeon dragon to a dragon stack of the army, or summons a temporary stack of
// Cave Dragons without one. No specialization ID in the hero data: Raelag by name.

static const TriggerVisual stack_visual = { nullptr, 0, "happy" };       // on the grown dragon stack
static const TriggerLog log_line = { "/Text/Game/Artfsets/9/Name.txt",
	L"{source}'s {target} grow to {value}." };

static void dungeon_dragon(Battle& battle, const HeroSide& own, DragonCall& call) {
	if (!is_hero_named(own.hero, "Raelag")) return;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_DEEP_DRAGON)) {
		// The stack is replaced by a bigger one under the same name, at the same place
		std::string name = unit_name(battle.combat, unit);
		int type = creature_type(unit);
		int count = unit->count() + 1;
		float atb = unit->atb();
		int position[4] = { 0 };
		unit->position(position);
		combat_log(battle, log_line, own.hero_unit, unit, count);
		remove_unit(unit);
		call.done = true;
		ICombatUnit* stack = add_stack(battle, own.army, type, count, position[0], position[1], name, false);
		if (!stack) return;
		combat_starting_army(own.side)[name] = count;
		stack->set_atb(call.full_atb ? atb_full : atb);
		combat_visual(battle, stack, stack_visual);
		return;
	}
	call.creature = CREATURE_DEEP_DRAGON;
}

HERO(Raelag) {
	dragon_set_call.tune(dungeon_dragon);
}
