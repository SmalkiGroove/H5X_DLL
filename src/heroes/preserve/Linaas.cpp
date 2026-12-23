#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"
#include <algorithm>

// Linaas (Wyngaal). Tracker: at the start of combat, friendly creatures that are not in the back row move 3 tiles forward,
// if there is no obstacle there.

static const int attacker_back = 2;      // the columns at the two ends of the battlefield
static const int defender_back = 15;
static const int advance = 3;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the walk is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Preserve/Wyngaal/Name.txt",
	L"{target} moves forward." };

struct Stack { ICombatUnit* unit; int x; int y; };

static void forward(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_RASH)) return;
	int step = own.side == 0 ? 1 : -1;
	int back = own.side == 0 ? attacker_back : defender_back;
	std::vector<Stack> stacks;
	for (ICombatUnit* unit : creature_stacks(own.army)) {
		int cell[4] = { 0 };
		unit->position(cell);
		if (cell[0] != back) stacks.push_back({ unit, cell[0], cell[1] });
	}
	// The front ones first, out of the way of those behind
	std::sort(stacks.begin(), stacks.end(), [step](const Stack& a, const Stack& b) { return a.x * step > b.x * step; });
	int start = battle.start();
	for (const Stack& stack : stacks) {
		ICombatCommand* walk = plan_walk(battle, stack.unit, stack.x + advance * step, stack.y, start);
		if (!walk) continue;
		combat_log(battle, log_line, own.hero_unit, stack.unit);
		combat_visual(battle, stack.unit, visual);
		run_walk(battle, stack.unit, walk);
	}
}

HERO(Linaas) {
	events::on_combat_start(when::specialization, forward);
}
