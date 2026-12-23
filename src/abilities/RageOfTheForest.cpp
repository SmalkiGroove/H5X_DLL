#include "pch.h"
#include "types/Abilities.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// ABILITY_RAGE_OF_THE_FOREST (Anger Treant): active from the combat start, without the player using the ability. The
// engine gives the effect SPELL_ABILITY_RAGE_OF_THE_FOREST (329) its behaviour: while the unit has it, its attack
// gets half its defense added, its defense is halved (FUN_008A32B0, func_GetUnitAttack), its initiative is raised
// (func_CombatCreature_GetInitiative) and Entangle is gone (func_CombatCreature_HasAbility). Adding the effect for
// the whole combat is what the ability does, minus its cast animation.

static const int combat_start_time = 10000;   // time of the combat start effects (as for the Frost freeze, sets/FrostSet.cpp)

static const TriggerLog log_line = { "/Text/Game/Creatures/Creature_abilities/Rage_of_the_forest/name.txt",
	L"{source} enraged from the start." };

static bool has_rage(ICombatUnit* unit) {
	return ((ICombatCreature*)unit)->has_ability(ABILITY_RAGE_OF_THE_FOREST);
}

static void add_effect(ICombatUnit* unit) {
	if (!has_rage(unit)) return;
	unit->add_permanent_effect(SPELL_ABILITY_RAGE_OF_THE_FOREST, 0, 0, 0, combat_start_time, nullptr);
	writeLog(INFO, "RageOfTheForest: effect added at the combat start, side " + std::to_string((int)unit->side()));
}

static void announce(Battle& battle) {
	for (int side = 0; side < 2; side++) {
		if (!battle.combat->army(side)) continue;
		for (ICombatUnit* unit : creature_stacks(battle.combat->army(side))) {
			if (has_rage(unit)) combat_log(battle, log_line, unit);
		}
	}
}

ABILITY(RageOfTheForest) {
	events::on_unit_setup(when::passive, add_effect);
	events::on_battle_start(when::passive, announce);
}
