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
	void fire_new_day(IWorld* world);
	void fire_income(IWorld* world);
	void fire_level_up(MapHero& hero);
	void fire_step(MapHero& hero);
	void fire_after_combat(IWorld* world, const CombatResult& result);
	void fire_skill(MapHero& hero, int skill, int mastery);
}
