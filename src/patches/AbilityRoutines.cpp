#include "pch.h"
#include "types/Spells.h"
#include "types/Abilities.h"
#include "CombatRoutines.h"
#include "CombatFeedback.h"

// CREATURE ABILITIES
//
// ABILITY_RAGE_OF_THE_FOREST (Anger Treant): active from the combat start, without the player using the ability. The
// engine gives the effect SPELL_ABILITY_RAGE_OF_THE_FOREST (329) its behaviour: while the unit has it, its attack
// gets half its defense added, its defense is halved (FUN_008A32B0, func_GetUnitAttack), its initiative is raised
// (func_CombatCreature_GetInitiative) and Entangle is gone (func_CombatCreature_HasAbility). Adding the effect for
// the whole combat is what the ability does, minus its cast animation.
//
// ABILITY_BALLISTA_COMMANDER (id 146, named ABILITY_AURA_OF_FIRE_VULNERABILITY in the mod's types.xml; the Marksman):
// when positioned directly in front of the ballista (column x = 2 + 13 * side, rows 5 and 6), the creature transfers its
// own ATB to it at the start of its turn: the ballista gets 100% ATB, and the creature loses 100% ATB minus 10% per base
// weekly growth in the stack. No effect with less than one weekly growth. At every such turn.

static const int combat_start_time = 10000;   // time of the combat start effects (same as ModStartingEffects.cpp)

static const int ballista_column_attacker = 2;
static const int ballista_column_step = 13;       // defender column = attacker column + 13
static const float atb_full = 1.0f;
static const float max_commander_atb = 0.999f;    // just behind the ballista
static const float commander_atb_per_growth = 10.0f;

void ability_unit_init(ICombatUnit* unit) {
	if (((ICombatCreature*)unit)->has_ability(ABILITY_RAGE_OF_THE_FOREST)) {
		unit->add_permanent_effect(SPELL_ABILITY_RAGE_OF_THE_FOREST, 0, 0, 0, combat_start_time, nullptr);
		writeLog(INFO, "RageOfTheForest: effect added at the combat start, side " + std::to_string((int)unit->side()));
	}
}

void ability_combat_start(Battle& battle) {
	for (int side = 0; side < 2; side++) {
		if (!battle.combat->army(side)) continue;
		for (ICombatUnit* unit : creature_stacks(battle.combat->army(side))) {
			if (((ICombatCreature*)unit)->has_ability(ABILITY_RAGE_OF_THE_FOREST)) {
				combat_log(battle, rage_of_the_forest_log, unit);
			}
		}
	}
}

static void ballista_commander(Battle& battle, ICombatUnit* unit) {
	ICombatUnit* ballista = side_ballista(unit->side());
	if (!ballista || ballista->is_dead()) return;
	int side = side_of(battle.combat, unit->side());
	int position[4] = { 0 };
	unit->position(position);
	if ((position[1] != 5 && position[1] != 6) || position[0] != ballista_column_attacker + side * ballista_column_step) return;

	float growths = ((ICombatCreature*)unit)->growth_ratio();
	if (growths < 1.0f) return;

	float atb = growths / commander_atb_per_growth;
	writeLog(INFO, "BallistaCommander: activated, growth ratio " + std::to_string(growths));
	combat_log(battle, ballista_commander_log, unit);
	combat_visual(battle, unit, ballista_commander_visual);
	ballista->set_atb(atb_full);
	unit->set_atb(atb < max_commander_atb ? atb : max_commander_atb);
}

void ability_turn(Battle& battle, ICombatUnit* unit) {
	if (is_creature(unit) && ((ICombatCreature*)unit)->has_ability(ABILITY_BALLISTA_COMMANDER)) {
		ballista_commander(battle, unit);
	}
}
