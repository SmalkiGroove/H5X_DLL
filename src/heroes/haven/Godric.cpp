#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Godric (GodricMP). Protector of Elrath: the hero casts Endurance on a random friendly creature for free each turn.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the cast is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Godric/Name.txt",
	L"{source} casts Endurance on {target}." };

static void endurance(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_SACRED_HAMMER)) return;
	std::vector<ICombatUnit*> allies = creature_stacks(own.army);
	// In a random order until the game accepts one
	while (!allies.empty()) {
		int pick = battle.random((int)allies.size());
		Battle start = battle;
		if (cast_free(battle, unit, SPELL_STONESKIN, allies[pick])) {
			combat_log(start, log_line, unit, allies[pick]);
			combat_visual(start, unit, visual);
			return;
		}
		allies.erase(allies.begin() + pick);
	}
	writeLog(INFO, "Godric: no creature to cast Endurance on");
}

HERO(Godric) {
	events::on_turn(when::specialization, endurance);
}
