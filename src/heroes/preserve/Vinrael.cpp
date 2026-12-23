#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Vinrael. Avatar of Wind: the hero casts Mass Haste for free when combat starts.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Preserve/Vinrael/Name.txt",
	L"{source} casts Mass Haste." };

static void mass_haste(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_HASTE)) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	cast_free(battle, own.hero_unit, SPELL_MASS_HASTE, nullptr);
}

HERO(Vinrael) {
	events::on_combat_start(when::specialization, mass_haste);
}
