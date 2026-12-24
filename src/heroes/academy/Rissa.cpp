#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Rissa. Time Shifter: on the turn of the hero, the ATB of every creature is randomized between 0% and 99%, the minimum
// of her own raised by 1% per hero level and the maximum of the enemy's lowered by as much. The hero skips her next
// turn, and randomizes again on the one after.

static const TriggerVisual visual = { nullptr, SPELL_HASTE, nullptr };      // on the hero
static const TriggerLog shift_line = { "/Text/Game/Heroes/Specializations/Academy/Rissa/Name.txt",
	L"{source} shifts time." };
static const TriggerLog skip_line = { "/Text/Game/Heroes/Specializations/Academy/Rissa/Name.txt",
	L"{source} skips a turn." };

struct Skips { bool side[2]; };          // the next turn of the hero of the side is skipped
static PerCombat<Skips> skips;

// percentages, both included
static void randomize(Battle& battle, ICombatArmy* army, int low, int high) {
	if (high < low) high = low;
	for (ICombatUnit* unit : creature_stacks(army)) unit->set_atb((low + battle.random(high - low + 1)) * 0.01f);
}

static void time_shift(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_FEATHER_MAGE) || !is_academy(own.hero)) return;
	bool& skip = skips.value.side[own.side];
	if (skip) {
		// the control goes to the next unit (events/CombatHooks.cpp)
		skip = false;
		combat_log(battle, skip_line, unit);
		skip_turn(battle, unit, 0.0f);
		return;
	}
	skip = true;
	int level = own.hero->level();
	combat_log(battle, shift_line, unit);
	combat_visual(battle, unit, visual);
	randomize(battle, own.army, level < 99 ? level : 99, 99);
	randomize(battle, battle.combat->army(1 - own.side), 0, level < 99 ? 99 - level : 0);
}

HERO(Rissa) {
	events::on_turn(when::specialization, time_shift);
}
