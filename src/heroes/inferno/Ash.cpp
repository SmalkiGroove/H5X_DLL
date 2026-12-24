#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Ash. Pounder: the hero gets a full ATB each time a friendly creature stack dies. Jenova has the same specialization:
// told apart by the class.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the hero
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Inferno/Ash/Name.txt",
	L"{source} is spurred by the death of {target}." };

static void spur(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (!own.hero->has_spec(HERO_SPEC_OFFENDER) || !is_inferno(own.hero)) return;
	if (dead->side() != own.army || !is_creature(dead) || own.hero_unit->atb() >= atb_full) return;
	combat_log(battle, log_line, own.hero_unit, dead);
	combat_visual(battle, own.hero_unit, visual);
	own.hero_unit->set_atb(atb_full);
}

HERO(Ash) {
	events::on_stack_death(when::specialization, spur);
}
