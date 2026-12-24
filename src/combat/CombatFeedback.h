#pragma once

#include "combat/CombatActions.h"

// What the combat effects show. Each file of an effect declares its own entries, one per trigger, so that each can be
// changed on its own: ask which visual a new trigger should have. Nothing in a silent combat.

struct TriggerVisual {
	const char* sign;        // text file of the flying sign over the unit, nullptr = none
	int spell;               // spell whose visual is played on the unit, 0 = none
	const char* animation;   // animation of the unit ("happy", ...), nullptr = none
	const char* effect;      // named combat effect of the game played on the unit ("GOOD_MORALE"), nullptr = none
};

// The combat log line of a trigger: "<name>: <text>", in the colour of the source's side like the game's own lines.
// In the text: {source} = the unit that causes it, {target} = the unit it applies to, {value} = an amount or a count.
struct TriggerLog {
	const char* name;        // text file of the artifact, set, skill, specialization or ability name
	const wchar_t* text;
};

// The visual of a trigger on the unit, at the moment the effect acts at. The spell visual, the named effect and the
// animation go on the combat timeline at once; the flying sign (names of artifacts and sets) waits for the screen.
// at = the combat time the effects play at, 0 = now.
void combat_visual(const Battle& battle, ICombatUnit* unit, const TriggerVisual& visual, int at = 0);

// A line in the combat log. source gives the colour and {source}, target gives {target}; the names are read now. Call it
// BEFORE the action it announces: the line goes ahead of the lines of anything at the same time or later.
void combat_log(const Battle& battle, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target = nullptr,
	int value = 0);

// A stack that joins the side for the combat (add_stack_at_side), with its combat log line: the hero as {source}, the
// stack as {target}, its size as {value}. nullptr when the field has no room.
ICombatUnit* summon_stack(Battle& battle, const HeroSide& own, int type, int count, int offset, const TriggerLog& log);
// A temporary stack of the hero's side where a creature has just died: it appears during the visual, once the death is
// over, in place of the game's gating effect. {target} = the new stack, {value} = its size. nullptr without room.
ICombatUnit* raise_stack(Battle& battle, const HeroSide& own, ICombatUnit* dead, int type, int count,
	const std::string& name, const TriggerVisual& visual, const TriggerLog& log);

// Adds what was queued to the arena screen (events/ScreenHooks.cpp).
void __fastcall combat_screen_update(char* manager);
