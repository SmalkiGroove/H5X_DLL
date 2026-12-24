#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Vayshan (Ohtarig). Black Hand: Scouts start combats with 100% ATB.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the Scouts
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Dungeon/Vayshan/Name.txt",
	L"{target} starts with a full ATB." };

static void scouts_first(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_SAVAGE)) return;
	for (ICombatUnit* scouts : creature_stacks(own.army, CREATURE_SCOUT)) {
		combat_log(battle, log_line, own.hero_unit, scouts);
		combat_visual(battle, scouts, visual);
		scouts->set_atb(atb_full);
	}
}

HERO(Vayshan) {
	events::on_combat_start(when::specialization, scouts_first);
}
