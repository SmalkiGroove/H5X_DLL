#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Grok. Rusher: the hero starts combats with a full ATB. (The movement and Teleport parts of the specialization are not
// combat effects of this file.)

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the hero
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Inferno/Grok/Name.txt",
	L"{source} rushes in." };

static void rush(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_BEATER)) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	own.hero_unit->set_atb(atb_full);
}

HERO(Grok) {
	events::on_combat_start(when::specialization, rush);
}
