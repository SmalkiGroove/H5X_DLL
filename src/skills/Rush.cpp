#include "pch.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (21) Rush: a random creature in the hero's army starts with 100% ATB.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };        // on the boosted stack
static const TriggerLog log_line = { "/Text/Game/Skills/Common/Training/Rush/Name.txt",
	L"{target} starts with a full ATB." };

static void rush(Battle& battle, const HeroSide& own) {
	if (own.hero->skill_mastery(PERK_RUSH) < 1) return;
	std::vector<ICombatUnit*> stacks = creature_stacks(own.army);
	if (stacks.empty()) return;
	ICombatUnit* unit = stacks[battle.random((int)stacks.size())];
	unit->set_atb(atb_full);
	combat_log(battle, log_line, own.hero_unit, unit);
	combat_visual(battle, unit, visual);
}

SKILL(Rush) {
	events::on_combat_start(when::skill + 20, rush);     // after the summons: they can be picked
}
