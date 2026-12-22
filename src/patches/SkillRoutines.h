#pragma once

#include "structs/Combat.h"

// Skill and perk routines that used to be Lua (heroes-expansion skills-routines-combat.lua). Called by the combat hooks
// of other patches, on the machine that runs the combat script.

// Combat start, for the hero of the side, before its artifact routines (the hook of ArtifactRoutines.cpp).
void skill_combat_start(IArena* arena, ICombat* combat, int side);
// Start of a unit's turn (the turn hook of AbilityRoutines.cpp).
void skill_routines_turn(int* manager, ICombatUnit* unit);
// Every screen update (CombatCommands.cpp): runs Guardian Angel while the end of the combat is held for it.
void skill_routines_arena(IArena* arena);      // every combat, on every machine
