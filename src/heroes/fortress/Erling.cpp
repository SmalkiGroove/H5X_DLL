#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Erling (Egil). Grand Patriarch: Rune Priests start combats with 100% ATB.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the Rune Priests
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Erling/Name.txt",
	L"{target} starts with a full ATB." };

static void priests_first(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_MAGISTER)) return;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_RUNE_MAGE)) {
		combat_log(battle, log_line, own.hero_unit, unit);
		combat_visual(battle, unit, visual);
		unit->set_atb(atb_full);
	}
}

HERO(Erling) {
	events::on_combat_start(when::specialization, priests_first);
}
