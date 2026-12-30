#pragma once

#include "adventure/AdventureActions.h"
#include "combat/CombatActions.h"
#include <map>
#include <string>
#include <vector>

// The moments of the game an effect can act at. Each hero, artifact, set, skill and ability has its own file under
// src/heroes, src/artifacts, src/skills and src/abilities, which registers its functions here: adding one is adding a
// file. The engine hooks that fire these events are in this folder.
//
//     static bool sky_rider(Battle& battle, const HeroSide& own, ICombatUnit* diver) { ... }
//     HERO(Gabrielle) { events::on_dive(when::specialization, sky_rider); }
//
// Combat events happen inside the engine's combat simulation, which every machine executes: act on the units directly
// (combat/CombatActions.h). Adventure map events happen inside the world simulation, the same way: act on the hero and
// its player directly (adventure/AdventureActions.h).

// Effects of the same moment run lowest first; add to a value to run after another effect of the same group
namespace when {
	const int passive = 0;            // what is already active
	const int upkeep = 50;            // restored at the start of a turn
	const int skill = 100;
	const int specialization = 200;
	const int artifact = 300;
	const int answer = 400;           // reacts to everything else
}

namespace events {
	typedef void (*BattleHandler)(Battle& battle);
	typedef void (*HeroHandler)(Battle& battle, const HeroSide& own);
	typedef void (*UnitHandler)(Battle& battle, ICombatUnit* unit);
	typedef void (*HeroUnitHandler)(Battle& battle, const HeroSide& own, ICombatUnit* unit);
	typedef bool (*DiveHandler)(Battle& battle, const HeroSide& own, ICombatUnit* diver);
	typedef bool (*EndCheckHandler)(Battle& battle);
	typedef void (*UnitSetupHandler)(ICombatUnit* unit);
	typedef void (*EquipHandler)(IHero* hero);
	typedef void (*MapHandler)(MapHero& hero);
	typedef void (*SkillHandler)(MapHero& hero, int mastery);

	// The resources a day brings to a player
	struct Income {
		int amounts[7] = {};
		bool new_week = false;       // the day starts a week (never day 1)
		void add(Resource resource, int amount) { amounts[resource] += amount; }
	};
	typedef void (*IncomeHandler)(MapHero& hero, Income& income);

	// A finished combat, seen by one of its two heroes (own = the hero's side)
	struct CombatEnd {
		const CombatResultSide& own;
		const CombatResultSide& enemy;
		bool won;
	};
	typedef void (*CombatEndHandler)(MapHero& hero, const CombatEnd& combat);

	// Combat start: once for the battle, or once for each side with a hero (attacker first)
	void on_battle_start(int order, BattleHandler handler);
	void on_combat_start(int order, HeroHandler handler);
	// A unit gets the control: any unit, or the units of a side with a hero (own = their side)
	void on_unit_turn(int order, UnitHandler handler);
	void on_turn(int order, HeroUnitHandler handler);
	// The unit has spent the turn it had
	void on_turn_end(int order, HeroUnitHandler handler);
	// A creature stack died: once for each side with a hero (unit->side() tells whose it was)
	void on_stack_death(int order, HeroUnitHandler handler);
	// An action is over: once for each side with a hero
	void on_between_actions(int order, HeroHandler handler);
	// A Battle Dive takes off (own = the diver's side): true lands it at once
	void on_dive(int order, DiveHandler handler);
	// The combat could end: true holds it for one more action
	void on_combat_end_check(int order, EndCheckHandler handler);
	// The engine sets up the starting effects of a creature
	void on_unit_setup(int order, UnitSetupHandler handler);
	// The equipment of a hero changed
	void on_equip(int order, EquipHandler handler);

	// Adventure map. A day or a week starts (never day 1): once for each hero of each player, garrisons included. All the
	// week effects run before the day ones.
	void on_new_day(int order, MapHandler handler);
	void on_new_week(int order, MapHandler handler);
	// The daily income of a player: once for each of its heroes, garrisons included, before the day's other effects. The
	// game pays it and lists it under "Abilities" in the resource tooltip. It also computes it when a map starts, only to
	// show it, so a handler only reads the game. None in duel mode.
	void on_income(int order, IncomeHandler handler);
	// The game applies a skill of a hero: a starting skill, a skill learnt or a new rank of it. It may run again for a skill
	// already applied (Learning, at each level up): a one time grant is remembered with hero.save.
	void on_skill(int skill, int order, SkillHandler handler);
	// A hero gained a level (hero.level() is the new one)
	void on_level_up(int order, MapHandler handler);
	// A hero spent movement points on a step of its way (hero.hero->move_points() is what is left)
	void on_step(int order, MapHandler handler);
	// A combat is over, its losses, experience and loot applied: once for each of its heroes still on the map, the winner
	// first. None in duel mode.
	void on_after_combat(int order, CombatEndHandler handler);

	void clear_at_combat_start(void (*clear)(void* state), void* state);

	// Records the registrations of a file, run once the DLL is loaded (HERO, ARTIFACT... below)
	struct Registration {
		Registration(const char* name, void (*effects)());
	};
}

#define EFFECTS_OF(name) \
	static void name##_effects(); \
	static const events::Registration name##_registration(#name, name##_effects); \
	static void name##_effects()

#define HERO(name) EFFECTS_OF(name)
#define ARTIFACT(name) EFFECTS_OF(name)
#define ARTIFACT_SET(name) EFFECTS_OF(name)
#define SKILL(name) EFFECTS_OF(name)
#define ABILITY(name) EFFECTS_OF(name)

// State an effect keeps during a combat, cleared at each combat start
template <typename T> struct PerCombat {
	T value{};
	PerCombat() {
		events::clear_at_combat_start([](void* self) { static_cast<PerCombat*>(self)->value = T{}; }, this);
	}
	PerCombat(const PerCombat&) = delete;
};

// A value of an effect that other effects change: how a specialization improves a skill or a set. The file of the skill
// declares it, the file of the hero tunes it.
template <typename T> class Tunable {
public:
	typedef void (*Change)(Battle& battle, const HeroSide& own, T& value);
	void tune(Change change) { changes.push_back(change); }
	T apply(Battle& battle, const HeroSide& own, T value) const {
		for (Change change : changes) change(battle, own, value);
		return value;
	}
private:
	std::vector<Change> changes;
};

// The creature stacks of the side at the combat start: script name -> creatures
std::map<std::string, int>& combat_starting_army(int side);
