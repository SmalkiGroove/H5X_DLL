#include "pch.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// War set (24), 4 pieces: the creatures of tier 1, 2 and 3 gain 100% ATB when an enemy stack is killed.

static const int max_tier = 3;

static const TriggerVisual visual = { "/Text/Game/Artfsets/14/Name.txt", 0, nullptr };
static const TriggerVisual stack_visual = { nullptr, 0, nullptr, "GOOD_MORALE" };   // on each boosted stack
static const TriggerLog log_line = { "/Text/Game/Artfsets/14/Name.txt",
	L"{source}'s low tier stacks act next." };

static void boost(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() == own.army || own.hero->artifact_set_count(ARTIFACT_SET_WAR) < 4) return;
	std::vector<ICombatUnit*> boosted;
	for (ICombatUnit* unit : creature_stacks(own.army)) {
		if (((ICombatStack*)unit->combat_stack())->tier() <= max_tier) boosted.push_back(unit);
	}
	if (boosted.empty()) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	for (ICombatUnit* unit : boosted) {
		unit->set_atb(atb_full);
		combat_visual(battle, unit, stack_visual);
	}
}

ARTIFACT_SET(WarSet) {
	events::on_stack_death(when::artifact + 20, boost);
}
