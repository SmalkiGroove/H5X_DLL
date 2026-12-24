#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Sorgal (Ferigl). Beastmaster: on each Riders turn, 20% + 2% per hero level that the Hydras get 100% ATB. Rolled at
// the start of the turn, with a bar just short of full: a full one would give them the control the Riders have.

static const TriggerVisual rider_visual = { nullptr, 0, "happy" };               // on the Riders whose turn starts
static const TriggerVisual hydra_visual = { nullptr, SPELL_ENCOURAGE, nullptr };  // on the Hydras
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Dungeon/Sorgal/Name.txt",
	L"{target} is spurred into action." };

static void spur_hydras(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!is_creature(unit) || creature_family(unit) != CREATURE_RIDER) return;
	if (!own.hero->has_spec(HERO_SPEC_RIDERS)) return;
	std::vector<ICombatUnit*> hydras = creature_stacks(own.army, CREATURE_HYDRA);
	if (hydras.empty() || battle.random(100) >= 20 + 2 * own.hero->level()) return;
	bool spurred = false;
	for (ICombatUnit* hydra : hydras) {
		if (hydra->atb() >= atb_next) continue;
		if (!spurred) combat_visual(battle, unit, rider_visual);
		spurred = true;
		combat_log(battle, log_line, own.hero_unit, hydra);
		combat_visual(battle, hydra, hydra_visual);
		hydra->set_atb(atb_next);
	}
}

HERO(Sorgal) {
	events::on_turn(when::specialization, spur_hydras);
}
