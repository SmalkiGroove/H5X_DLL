#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Nathir (Astral). Mad Chemist: the turn of the Ballista always follows the turn of the hero.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the Ballista
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Academy/Nathir/Name.txt",
	L"{target} is ready to fire again." };

static void ballista_next(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_BOMBARDIER) || !is_academy(own.hero)) return;
	ICombatUnit* ballista = side_ballista(own.army);
	if (!ballista || ballista->atb() >= atb_next) return;
	combat_log(battle, log_line, own.hero_unit, ballista);
	combat_visual(battle, ballista, visual);
	ballista->set_atb(atb_next);
}

HERO(Nathir) {
	events::on_turn_end(when::specialization, ballista_next);
}
