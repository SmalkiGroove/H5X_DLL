#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Gabrielle (RedHeavenHero06). Sky Rider: Griffins dive instantly (the Battle Dive of unevolved Griffins is already given
// by the exe, 0x008A3736).

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the dive is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Gabrielle/Name.txt",
	L"{target} dives at once." };

static bool instant_dive(Battle& battle, const HeroSide& own, ICombatUnit* diver) {
	if (!own.hero->has_spec(HERO_SPEC_GRIFFINS)) return false;
	if (!diver->combat_stack() || creature_family(diver) != CREATURE_GRIFFIN) return false;
	combat_log(battle, log_line, own.hero_unit, diver);
	combat_visual(battle, own.hero_unit, visual);
	return true;
}

HERO(Gabrielle) {
	events::on_dive(when::specialization, instant_dive);
}
