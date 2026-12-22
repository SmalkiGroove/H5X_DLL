#include "pch.h"
#include "types/Spells.h"
#include "types/Abilities.h"
#include "AbilityRoutines.h"
#include "ArtifactRoutines.h"
#include "CombatCommands.h"
#include "LuaScript.h"
#include <map>

// CREATURE ABILITY ROUTINES (ported from the combat Lua, abilities-routines-combat.lua)
//
// ABILITY_RAGE_OF_THE_FOREST (Anger Treant): active from the combat start, without the player using the ability. The
// engine gives the effect SPELL_ABILITY_RAGE_OF_THE_FOREST (329) its behaviour: while the unit has it, its attack
// gets half its defense added, its defense is halved (FUN_008A32B0, func_GetUnitAttack), its initiative is raised
// (func_CombatCreature_GetInitiative) and Entangle is gone (func_CombatCreature_HasAbility). Adding the effect for
// the whole combat is what the ability does, minus the cast animation the Lua command played.
//
// ABILITY_BALLISTA_COMMANDER (id 146, named ABILITY_AURA_OF_FIRE_VULNERABILITY in the mod's types.xml; the Marksman):
// at the start of the unit's turn, when it stands on the column next to its side's ballista (x = 2 + 13 * side, rows
// 5 and 6) and the stack is at least one weekly growth, every other such turn the ballista gets its ATB to the maximum
// and the unit's ATB drops to stack / (10 weekly growths), at most 0.999 (the unit loses its turn, the ballista plays).
// Hook at the start of func_CombatTurn (0x0056FEF0), the engine call behind the Lua UnitMove: it runs twice per unit
// turn, so a unit is handled once until another unit's turn comes. The ATB changes are CSetATBValue commands posted
// through the combat arena (what the Lua setATB does), so every machine executes them in order. Like the Lua script,
// it only runs on the machine that loaded the combat script (+0x4F0 of the manager, see EnableScripts.cpp), the one
// machine in multiplayer.
// The activation shows the "Ballista Commander activated" flying sign and plays the unit's "happy" animation
// (ballista_commander_visual, CombatVisuals.h). Both abilities add their combat log line (CombatVisuals.h).

void CombatTurnFork();

int CombatTurn_fork = 0x0056FEF0;     // func_CombatTurn: sub esp,0Ch / push esi / push edi (ecx = manager, [esp+4] = unit)
int CombatTurn_return = 0x0056FEF5;

void AbilityRoutines_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, CombatTurn_fork, 5, CombatTurnFork, 0, 0, 0 });
}

static const int combat_start_time = 10000;   // time of the combat start effects (same as ModStartingEffects.cpp)

enum {
	WAR_MACHINE_BALLISTA = 1
};

static const int ballista_column_attacker = 2;
static const int ballista_column_step = 13;       // defender column = attacker column + 13
static const float ballista_atb = 2.0f;           // capped at 1.25 by the engine
static const float max_commander_atb = 0.999f;
static const float commander_atb_per_growth = 10.0f;

static ICombatUnit* last_turn_unit = nullptr;               // unit of the last handled turn (the Lua CURRENT_UNIT)
static std::map<ICombatUnit*, bool> ballista_turn_active;   // per unit: next qualifying turn gives its ATB

void ability_routines_combat_start(ICombatUnit* unit) {
	last_turn_unit = nullptr;
	ballista_turn_active.clear();
	if (((ICombatCreature*)unit)->has_ability(ABILITY_RAGE_OF_THE_FOREST))
	{
		unit->add_permanent_effect(SPELL_ABILITY_RAGE_OF_THE_FOREST, 0, 0, 0, combat_start_time, nullptr);
		writeLog(INFO, "RageOfTheForest: effect added at the combat start, unit " + std::to_string((int)unit) + " side " + std::to_string((int)unit->side()));
	}
}

void ability_routines_log_start(IArena* arena, ICombat* combat) {
	for (int side = 0; side < 2; side++) {
		if (!combat->army(side)) continue;
		SideUnits units(combat->army(side));
		for (int i = 0; i < units.size(); i++) {
			ICombatUnit* unit = units[i];
			if (unit && is_creature(unit) && ((ICombatCreature*)unit)->has_ability(ABILITY_RAGE_OF_THE_FOREST)) {
				queue_log_line(arena, rage_of_the_forest_log, unit);
			}
		}
	}
}

// The ballista of the unit's side, nullptr without one (collect_all_combat_units gives the creatures only).
static ICombatUnit* side_ballista(ICombatUnit* unit) {
	SideUnits units(unit->side());
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* other = units[i];
		if (other && war_machine_type(other) == WAR_MACHINE_BALLISTA) return other;
	}
	return nullptr;
}

static void ballista_commander(int* manager, ICombatCreature* unit) {
	ICombatUnit* ballista = side_ballista(unit);
	if (!ballista) { writeLog(INFO, "BallistaCommander: no ballista on the side of the unit"); return; }

	ICombat* combat = (ICombat*)unit->combat();
	int side = unit->side() == combat->army(0) ? 0 : 1;
	int position[4] = { 0 };
	unit->position(position);
	if ((position[1] != 5 && position[1] != 6) || position[0] != ballista_column_attacker + side * ballista_column_step) {
		writeLog(INFO, "BallistaCommander: unit at (" + std::to_string(position[0]) + ", " + std::to_string(position[1]) + "), not next to the ballista");
		return;
	}

	float growths = unit->growth_ratio();
	if (growths < 1.0f) { writeLog(INFO, "BallistaCommander: growth ratio " + std::to_string(growths) + " < 1"); return; }

	bool& active = ballista_turn_active.emplace(unit, true).first->second;
	if (active) {
		IArena* arena = combat_arena(manager);
		if (!arena) return;
		float atb = growths / commander_atb_per_growth;
		writeLog(INFO, "BallistaCommander: activated, growth ratio " + std::to_string(growths));
		queue_trigger_visual(arena, unit, ballista_commander_visual);
		write_log_line(arena, ballista_commander_log, unit);
		post_set_atb(arena, ballista, ballista_atb);
		post_set_atb(arena, unit, atb < max_commander_atb ? atb : max_commander_atb);
	}
	active = !active;
}

// unit = the unit whose turn starts (any kind)
static void __stdcall combat_turn(int* manager, ICombatUnit* unit) {
	if (!unit || !combat_has_script(manager)) return;
	if (unit == last_turn_unit) return;
	last_turn_unit = unit;
	if (engine_object_released((int*)unit)) return;
	artifact_routines_turn(manager, unit);
	if (!unit->combat_stack()) return;                              // creature abilities only
	if (((ICombatCreature*)unit)->has_ability(ABILITY_BALLISTA_COMMANDER)) {
		writeLog(INFO, "BallistaCommander: turn of a unit with the ability");
		ballista_commander(manager, (ICombatCreature*)unit);
	}
}

// ecx = combat script manager, [esp+4] = unit, [esp+8] = "play the turn normally" flag
__declspec(naked) void CombatTurnFork() {
	__asm
	{
		pushad
		push dword ptr [esp + 0x24]
		push ecx
		call combat_turn
		popad
		sub esp, 0x0C
		push esi
		push edi
		jmp [CombatTurn_return]
	}
}
