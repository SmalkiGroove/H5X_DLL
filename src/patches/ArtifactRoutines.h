#pragma once

// Artifact routines that used to be Lua (heroes-expansion artifacts-routines-combat.lua).

// Start of a unit's turn, on the machine that runs the combat script (the turn hook of AbilityRoutines.cpp).
// manager = combat script manager, unit = any living CombatUnit.
void artifact_routines_turn(int* manager, ICombatUnit* unit);

// (144) Sentinel's Blade: the hero learns Blade Barrier for good. Called after every equip change by ArtfsetExpand.cpp.
void artifact_teach_spells(IHero* hero);
