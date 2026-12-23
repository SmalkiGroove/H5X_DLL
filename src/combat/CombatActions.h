#pragma once

#include "structs/Combat.h"
#include <string>
#include <vector>

// What the combat effects read and do. They run inside the engine's combat simulation (events/CombatHooks.cpp), which
// every machine executes, so they act on the units directly: no script command is posted, and random picks use the
// combat's own generator (ICombat::random_generator), like the game's random combat effects.

// The moment an effect acts at. Each action starts once the animations before it are over and moves time to its end.
struct Battle {
	ICombat* combat;
	int time;

	// When the next action starts
	int start() const;
	// A random number in [0, range)
	int random(int range) const;
};

// A side of the combat that has a hero
struct HeroSide {
	int side;                  // 0 attacker, 1 defender
	ICombatArmy* army;
	IHero* hero;
	ICombatUnit* hero_unit;    // the hero on the battlefield
};
// false when the side has no hero
bool hero_side(ICombat* combat, int side, HeroSide& own);

const float atb_full = 1.0f;

// --- actions ---

// The caster casts the spell for free: no mana, no ATB, no turn (as the Vessel of Elrath). target = nullptr for a mass
// spell. false when the game does not allow this spell on this target.
bool cast_free(Battle& battle, ICombatUnit* caster, int spell, ICombatUnit* target);
// The shooter shoots at the target out of turn (as the Elven Volley): no ATB.
void shoot(Battle& battle, ICombatUnit* shooter, ICombatUnit* target);
// The same without shooting: the attacker hits the target it stands next to.
void strike(Battle& battle, ICombatUnit* attacker, ICombatUnit* target);
// The unit uses a special ability on itself (Warm-Up), its ATB unchanged.
void use_ability(Battle& battle, ICombatUnit* unit, int spell);
// A new stack of the army, returned at once (nullptr when the field has no room). x, y = -1: any free cell of the column
// or row. summoned = gone after the combat.
ICombatUnit* add_stack(Battle& battle, ICombatArmy* army, int type, int count, int x, int y, const std::string& name,
	bool summoned);
// The same with a new script name, in the column `offset` from the side's end of the battlefield, on any free row.
ICombatUnit* add_stack_at_side(Battle& battle, int side, int type, int count, int offset, bool summoned);
void remove_unit(ICombatUnit* unit);
// The unit plays one of its animations once ("happy"...).
void play_animation(ICombatUnit* unit, const char* name);
// The game's Guardian Angel effect of the army on this stack, from this time; returns when it ends
// (events/FinishCheckHooks.cpp).
int play_guardian_angel(ICombatArmy* army, ICombatUnit* target, int time);

// --- queries ---

// Script name of a unit, as the Lua GetUnits returns it.
std::string unit_name(ICombat* combat, ICombatUnit* unit);
// Machine type of a war machine unit (1 ballista), 0 for any other unit.
int war_machine_type(ICombatUnit* unit);
// A creature stack: neither a hero nor a war machine (the Lua CREATURE).
bool is_creature(ICombatUnit* unit);
// Creature id of a creature stack (types/Creatures.h).
int creature_type(ICombatUnit* unit);
// The base creature of the stack: CREATURE_ARCHER for Archers, Marksmen and Longbowmen.
int creature_family(ICombatUnit* unit);
// The living creature stacks of the side, all of them or those of a base creature.
std::vector<ICombatUnit*> creature_stacks(ICombatArmy* army);
std::vector<ICombatUnit*> creature_stacks(ICombatArmy* army, int family);
// The hero is a Knight or a Saint: tells apart the specializations that other factions share.
bool is_haven(IHero* hero);
// The ballista of the side, nullptr without one.
ICombatUnit* side_ballista(ICombatArmy* army);
// 0 attacker, 1 defender
int side_of(ICombat* combat, ICombatArmy* army);
// The hero has this script name. Only for the heroes without a specialization ID in their data (Maeve, Raelag, Marder,
// Arniel): use has_spec and hero_class for the others.
bool is_hero_named(IHero* hero, const char* name);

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
