#pragma once

#include "events/Events.h"

// Used by the engine hooks only: runs what the effect files registered (Events.h).
namespace events {
	// Runs every file's registration, once
	void register_effects();

	void fire_combat_start(Battle& battle);
	void fire_turn(Battle& battle, ICombatUnit* unit);
	void fire_turn_end(Battle& battle, ICombatUnit* unit);
	void fire_stack_death(Battle& battle, ICombatUnit* unit);
	void fire_between_actions(Battle& battle);
	bool fire_dive(Battle& battle, ICombatUnit* diver);
	bool fire_combat_end_check(Battle& battle);
	void fire_unit_setup(ICombatUnit* unit);
	void fire_equip(IHero* hero);
}
