#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Freyda (Axel). White Knight: the hero casts Prayer at the start of combat.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the cast is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Freyda/Name.txt",
	L"{source} casts Prayer." };

static void prayer(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_WHITE_KNIGHT)) return;
	Battle start = battle;
	if (!cast_free(battle, own.hero_unit, SPELL_PRAYER, nullptr)) {
		writeLog(INFO, "Freyda: Prayer refused");
		return;
	}
	combat_log(start, log_line, own.hero_unit);
	combat_visual(start, own.hero_unit, visual);
}

HERO(Freyda) {
	events::on_combat_start(when::specialization, prayer);
}
