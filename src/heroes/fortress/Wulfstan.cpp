#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Wulfstan. Workshop Expert: the Ballista starts combats with 100% ATB. Vittorio has the same specialization: told
// apart by the class.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the Ballista
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Wulfstan/Name.txt",
	L"{target} starts with a full ATB." };

static void ballista_first(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_WAR_MACHINES) || !is_fortress(own.hero)) return;
	ICombatUnit* ballista = side_ballista(own.army);
	if (!ballista) return;
	combat_log(battle, log_line, own.hero_unit, ballista);
	combat_visual(battle, ballista, visual);
	ballista->set_atb(atb_full);
}

HERO(Wulfstan) {
	events::on_combat_start(when::specialization, ballista_first);
}
