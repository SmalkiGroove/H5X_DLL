#pragma once

#include "structs/Combat.h"

// Creature ability routines that used to be Lua (heroes-expansion abilities-routines-combat.lua).
// Called by the combat hooks of other patches.

// Combat start, on every creature (ModStartingEffects.cpp, func_InitCombatEffects). unit = creature CombatUnit.
void ability_routines_combat_start(ICombatUnit* unit);

// Combat start, once, on the machine that loaded the combat script: the combat log lines of the abilities active
// from the start.
void ability_routines_log_start(IArena* arena, ICombat* combat);
