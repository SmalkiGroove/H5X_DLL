#pragma once

#include "structs/Combat.h"
#include "CombatVisuals.h"
#include <string>

// Shared helpers of the native combat routines (AbilityRoutines.cpp, ArtifactRoutines.cpp), which replace the combat
// Lua routines. manager = combat script manager (this of func_CombatTurn / func_CombatDeath).

// The arena the script commands are posted through, nullptr (and an error in the log) when the manager has none.
IArena* combat_arena(int* manager);
// The combat script is loaded on this machine: the one machine that runs the routines in multiplayer (see
// EnableScripts.cpp). The changes reach the other machines through the posted commands.
bool combat_has_script(int* manager);

// Same as the Lua setATB: the unit's ATB is set when the command executes.
void post_set_atb(IArena* arena, ICombatUnit* unit, float value);
// Same as the Lua SetUnitManaPoints, but the mana is also set at once on this machine: the command runs later, and
// another routine may read the mana before (several stacks dying at once).
void set_mana(IArena* arena, ICombatUnit* unit, int value);

// Same as the Lua SummonCreature (summoned = true: gone after the combat) and AddCreature (false): a new stack of
// the side. x, y = -1: any free cell of the column / row. name = script name of the stack.
void post_add_creature(IArena* arena, ICombatArmy* side, int type, int count, int x, int y, const std::string& name,
	bool summoned);
// Same as the Lua UnitCastAimedSpell, but nothing happens (false) when the engine refuses the target.
bool post_unit_cast(IArena* arena, ICombatUnit* caster, int spell, ICombatUnit* target);
// The vanilla cast behind the Lua casts (0x00566940): validates, then posts the cast command. target = nullptr for
// an area spell on the cell.
bool cast_spell_command(int* caster, int* target, int* arena, int spell, int* cell);
// Same as the Lua commandMoveAttack(attacker, target): the attacker acts at once. false when it cannot.
bool post_forced_attack(IArena* arena, ICombatUnit* attacker, ICombatUnit* target);
// Same as the Lua removeUnit.
void post_remove_unit(IArena* arena, ICombatUnit* unit);
// The stack is only created when its command executes (the Lua waits for exist(name) before setATB): the ATB is set
// once a living unit of this name exists. count: wait for that stack size (a stack replaced under the same name),
// 0 = any. arrival: also shown on the unit then, nullptr = nothing.
void set_atb_when_present(IArena* arena, const std::string& name, float atb, int count, const TriggerVisual* arrival);

// A new stack of the side, in the column `offset` from its end, on any free row; summoned = gone after the combat.
// Returns its script name.
std::string add_stack(IArena* arena, ICombatArmy* army, int side, int type, int amount, int offset, bool summoned);

// Script name of a unit, as the Lua GetUnits returns it.
std::string unit_name(ICombat* combat, ICombatUnit* unit);
// Machine type of a war machine unit (1 ballista), 0 for any other unit.
int war_machine_type(ICombatUnit* unit);
// A creature stack: neither a hero nor a war machine (the Lua CREATURE).
bool is_creature(ICombatUnit* unit);
// The ballista of the side, nullptr without one.
ICombatUnit* side_ballista(ICombatArmy* side);
// The hero has this script name (the Lua GetHeroName).
bool is_hero_named(IHero* hero, const char* name);

// The visuals below are queued, not run at once: a routine runs as soon as the engine has resolved an action, before
// the screen has played it. The queue runs when the arena screen is idle again (CombatCommands_init hook).

// Floating text over the unit on this machine's screen, as the Lua ShowFlyingSign. path = a text file.
void queue_flying_sign(IArena* arena, ICombatUnit* unit, const char* path);
// The first visual of a spell (its SpellVisual) played on the unit, as the engine does for the mana Spirit Link
// gives to a hero. This machine only.
void queue_spell_effect(IArena* arena, ICombatUnit* unit, int spell_id);
// Same as the Lua playAnimation(unit, name, ONESHOT): posted command ("happy", ...).
void queue_animation(IArena* arena, ICombatUnit* unit, const char* name);

// What a trigger shows on the unit (its entry in CombatVisuals.h): the sign, the spell visual, the animation and the
// named effect.
void queue_trigger_visual(IArena* arena, ICombatUnit* unit, const TriggerVisual& visual);

// A line in the combat log of this machine (its entry in CombatVisuals.h). source gives the colour and {source},
// target gives {target}. The names are read now, the line appears with the queued visuals.
void queue_log_line(IArena* arena, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target = nullptr,
	int value = 0);

// The same line added at once, ahead of the lines of the actions the screen has yet to play. For a trigger that causes
// an action, at a time the screen is idle (a turn start).
void write_log_line(IArena* arena, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target = nullptr,
	int value = 0);

// Waits for the next stack of this creature to appear on the side: call before posting the command that creates it.
// Then shows visual on it (nullptr = nothing) and adds log (nullptr = none) with source, the stack as {target} and its
// size as {value}. The stack is found as a new one, not by name: a revived stack has the name of a dead one.
void watch_new_stack(IArena* arena, ICombatArmy* side, int type, const TriggerVisual* visual, const TriggerLog* log,
	ICombatUnit* source);

// Every unit of a side (war machines included), as the Lua GetUnits reads them (ICombatArmy vtable +0x64).
struct SideUnits {
	int list[3];
	explicit SideUnits(ICombatArmy* side);
	~SideUnits();
	int size() const { return (int)((char**)list[1] - (char**)list[0]); }
	// nullptr for an empty entry
	ICombatUnit* operator[](int index) const;
	SideUnits(const SideUnits&) = delete;
	SideUnits& operator=(const SideUnits&) = delete;
};
