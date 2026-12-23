#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Dougal (Orrin). Archer Commander: Archers start combats with 100% ATB.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the Archers
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Dougal/Name.txt",
	L"{target} starts with a full ATB." };

static void archers_first(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_ARCHERS)) return;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_ARCHER)) {
		combat_log(battle, log_line, own.hero_unit, unit);
		combat_visual(battle, unit, visual);
		unit->set_atb(atb_full);
	}
}

HERO(Dougal) {
	events::on_combat_start(when::specialization, archers_first);
}
