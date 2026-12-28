#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Stats.h"
#include "skills/PerLevelStat.h"
#include "combat/CombatFeedback.h"

// Hedwig (Vilma). Dwarven Formation: the Defense of the Defense skill is doubled; Dwarven creatures always execute the Defend order after their action, which cancels
// a prior Wait order. A stack with a good morale turn still gets it: the whole order, which spends a turn, is only given
// after a Wait (with the game's log line).

static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Hedwig/Name.txt",
	L"{target} takes the defend stance." };

static void hold_the_line(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!is_creature(unit) || creature_town(unit) != TOWN_FORTRESS) return;
	if (!own.hero->has_spec(HERO_SPEC_EVASIVE) || combat_stack_of(unit)->defending()) return;
	if (turn_was_wait(unit)) {
		order_defend(battle, unit);
		return;
	}
	combat_log(battle, log_line, unit, unit);
	take_defend_stance(battle, unit);
}

static void defense(HeroStat& stat) {
	if (stat.hero->has_spec(HERO_SPEC_EVASIVE)) stat.value += per_level_bonus(stat.hero, SKILL_DEFENSE);
}

HERO(Hedwig) {
	events::on_turn_end(when::specialization, hold_the_line);
	stats::primary_defense.add(step::flat, defense);
}
