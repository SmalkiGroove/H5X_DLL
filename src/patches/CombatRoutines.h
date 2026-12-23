#pragma once

#include "CombatActions.h"
#include <map>
#include <string>

// The native combat routines, which replace the mod's combat Lua scripts: one module per source of effects, called by
// CombatEvents.cpp from inside the engine's combat simulation, on every machine. Each effect does what its description
// text says, through the game's own actions (CombatActions.h).

// The creature stacks of the side at the combat start: script name -> creatures (CombatEvents.cpp).
std::map<std::string, int>& combat_starting_army(int side);

// AbilityRoutines.cpp
// Each creature, when the engine sets up its starting effects (ModStartingEffects.cpp, func_InitCombatEffects).
void ability_unit_init(ICombatUnit* unit);
void ability_combat_start(Battle& battle);
void ability_turn(Battle& battle, ICombatUnit* unit);

// ArtifactRoutines.cpp
void artifact_combat_start(Battle& battle);
void artifact_turn(Battle& battle, ICombatUnit* unit);
void artifact_between_actions(Battle& battle);
void artifact_death(Battle& battle, ICombatUnit* unit);

// SkillRoutines.cpp
void skill_combat_start(Battle& battle);
// After every other summon of the combat start: Elemental Balance answers them.
void skill_summons(Battle& battle);
void skill_turn(Battle& battle, ICombatUnit* unit);

// HeroRoutinesHaven.cpp
void haven_combat_start(Battle& battle);
void haven_turn(Battle& battle, ICombatUnit* unit);
// The unit has spent the turn it had.
void haven_turn_end(Battle& battle, ICombatUnit* unit);
// A dive takes off: true when the diver lands at once.
bool haven_instant_dive(ICombat* combat, ICombatUnit* diver);
