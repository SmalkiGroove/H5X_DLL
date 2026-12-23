#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Maeve. Beloved of the People: the Peasants act immediately after the hero's turn. The specialization has no ID in the
// hero data: Maeve by name.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };     // on the Peasants
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Maeve/Name.txt",
	L"{target} acts right after {source}." };

static void peasants_next(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !is_hero_named(own.hero, "Maeve")) return;
	for (ICombatUnit* peasants : creature_stacks(own.army, CREATURE_PEASANT)) {
		combat_log(battle, log_line, unit, peasants);
		combat_visual(battle, peasants, visual);
		peasants->set_atb(atb_full);
	}
}

HERO(Maeve) {
	events::on_turn_end(when::specialization, peasants_next);
}
