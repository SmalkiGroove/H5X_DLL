#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Zouleika. Potion Brewer: the First Aid Tent gets a full ATB after each turn of the hero. Kaspar has the same
// specialization: told apart by the class. (The potions and the healing are not combat effects of this file.)

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the First Aid Tent
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Zouleika/Name.txt",
	L"{target} is ready to heal." };

static void brew(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_EMPIRIC) || !is_stronghold(own.hero)) return;
	ICombatUnit* tent = side_war_machine(own.army, WAR_MACHINE_FIRST_AID_TENT);
	if (!tent || tent->is_dead() || tent->atb() >= atb_next) return;
	combat_log(battle, log_line, own.hero_unit, tent);
	combat_visual(battle, tent, visual);
	tent->set_atb(atb_next);
}

HERO(Zouleika) {
	events::on_turn_end(when::specialization, brew);
}
