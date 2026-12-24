#include "pch.h"
#include "types/Abilities.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "events/Stats.h"
#include "combat/CombatFeedback.h"

// Kilghan. Goblin King: on each turn of the hero, new Goblins join the combat, a tenth of the Goblins of the army at its
// start; the Goblins of the hero do not betray.

static const float recruit_atb = 0.5f;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the new stack is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Kilghan/Name.txt",
	L"{value} {target} answer the call." };

struct Recruits { int side[2]; };          // Goblins joining at each turn of the hero
static PerCombat<Recruits> recruits;

static void count_goblins(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_GOBLIN_KING)) return;
	int goblins = 0;
	for (ICombatUnit* stack : creature_stacks(own.army, CREATURE_GOBLIN)) goblins += stack->count();
	recruits.value.side[own.side] = goblins / 10;
}

static void call_goblins(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_GOBLIN_KING)) return;
	int amount = recruits.value.side[own.side];
	if (amount <= 0) return;
	ICombatUnit* stack = summon_stack(battle, own, CREATURE_GOBLIN, amount, 0, log_line);
	if (!stack) return;
	combat_visual(battle, stack, visual);
	stack->set_atb(recruit_atb);
}

static void loyal(AbilityQuery& rule) {
	if (rule.ability == ABILITY_TREACHERY && rule.hero && rule.hero->has_spec(HERO_SPEC_GOBLIN_KING)) rule.removed = true;
}

HERO(Kilghan) {
	events::on_combat_start(when::specialization, count_goblins);
	events::on_turn(when::specialization, call_goblins);
	stats::creature_ability.add(step::rule, loyal);
}
