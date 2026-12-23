#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Klaus (Sarge). Cavalry Commander: the hero uses Retaliation Strike on the largest stack of Cavaliers at the start of
// combat.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the cast is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Klaus/Name.txt",
	L"{target} receives Retaliation Strike." };

static void retaliation_strike(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_JOUSTING)) return;
	ICombatUnit* largest = nullptr;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_CAVALIER)) {
		if (!largest || unit->count() > largest->count()) largest = unit;
	}
	if (!largest) return;
	Battle start = battle;
	if (!cast_free(battle, own.hero_unit, SPELL_HOLY_CHARGE, largest)) {
		writeLog(INFO, "Klaus: Retaliation Strike refused");
		return;
	}
	combat_log(start, log_line, own.hero_unit, largest);
	combat_visual(start, own.hero_unit, visual);
}

HERO(Klaus) {
	events::on_combat_start(when::specialization, retaliation_strike);
}
