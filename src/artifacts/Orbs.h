#pragma once

#include "events/Events.h"
#include "events/Stats.h"
#include "types/Spells.h"
#include "combat/CombatFeedback.h"

// (192-195) Orbs of Air / Earth / Fire / Water: a stack of elementals of the kind joins the hero's army at the start of
// combats (10 + 20% of the maximum mana, so it scales with Knowledge), and the spells of that element deal +33% damage.
inline void summon_orb_elementals(Battle& battle, const HeroSide& own, int artifact, int elemental,
	const TriggerVisual& visual, const TriggerLog& log_line) {
	if (!own.hero->has_artifact(artifact)) return;
	combat_visual(battle, own.hero_unit, visual);
	summon_stack(battle, own, elemental, 10 + own.hero_unit->max_mana() / 5, 0, log_line);
}

inline void orb_elemental_damage(ElementalDamage& stat, int element, int artifact) {
	if (stat.element != element || !count_equipped_artifact(stat.inventory, artifact)) return;
	stat.scale(4.0f / 3.0f);
	notify_artifact_buff(stat.notify_context, 1, artifact, 0, 0);
}
