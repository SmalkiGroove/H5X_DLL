#pragma once

#include "CombatActions.h"
#include "CombatVisuals.h"

// What the native combat routines show (their entries in CombatVisuals.h). Nothing in a silent combat.

// The visual of a trigger on the unit, at the moment the routine acts at. The spell visual, the named effect and the
// animation go on the combat timeline at once; the flying sign (names of artifacts and sets) waits for the screen.
void combat_visual(const Battle& battle, ICombatUnit* unit, const TriggerVisual& visual);

// A line in the combat log. source gives the colour and {source}, target gives {target}; the names are read now. Call it
// BEFORE the action it announces: the line goes ahead of the lines of anything at the same time or later.
void combat_log(const Battle& battle, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target = nullptr,
	int value = 0);
