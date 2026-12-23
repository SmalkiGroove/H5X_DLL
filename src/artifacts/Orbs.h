#pragma once

#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (192-195) Orbs of Air / Earth / Fire / Water: a stack of elementals of the kind joins the hero's army at the start of
// combats (10 + 20% of the maximum mana, so it scales with Knowledge).
inline void summon_orb_elementals(Battle& battle, const HeroSide& own, int artifact, int elemental,
	const TriggerVisual& visual, const TriggerLog& log_line) {
	if (!own.hero->has_artifact(artifact)) return;
	combat_visual(battle, own.hero_unit, visual);
	summon_stack(battle, own, elemental, 10 + own.hero_unit->max_mana() / 5, 0, log_line);
}
