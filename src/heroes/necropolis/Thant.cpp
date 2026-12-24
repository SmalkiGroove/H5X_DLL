#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Thant. Maledictor: the hero casts Mass Weakness at the start of combat, without mana.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Necropolis/Thant/Name.txt",
	L"{source} weakens the enemy." };

static void malediction(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_MALEDICTOR)) return;
	Battle start = battle;
	if (!cast_free(battle, own.hero_unit, SPELL_MASS_CURSE, nullptr)) {
		writeLog(INFO, "Thant: Mass Weakness refused");
		return;
	}
	combat_log(start, log_line, own.hero_unit);
	combat_visual(start, own.hero_unit, visual);
}

HERO(Thant) {
	events::on_combat_start(when::specialization, malediction);
}
