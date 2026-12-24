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
const float atb_next = 0.999f;     // next, unless a unit has a full bar

// --- actions ---

// The caster casts the spell for free: no mana, no ATB, no turn (as the Vessel of Elrath). target = nullptr for a mass
// spell. false when the game does not allow this spell on this target.
bool cast_free(Battle& battle, ICombatUnit* caster, int spell, ICombatUnit* target);
// The same starting at `time`: casts on several units that overlap (Sorrow on every enemy).
bool cast_free(Battle& battle, ICombatUnit* caster, int spell, ICombatUnit* target, int time);
// The mana the unit would pay for the spell, as the game computes it: the free casts and abilities here take none, an
// effect that is paid for writes it off itself (set_current_mana).
int spell_cost(ICombatUnit* caster, int spell);
// The same for a spell cast on a cell of the battlefield (Summon Hive).
bool cast_free_at(Battle& battle, ICombatUnit* caster, int spell, int x, int y);
// The same starting at `time`, not once the animations before it are over: casts that overlap (Arcane Crystals).
bool cast_free_at(Battle& battle, ICombatUnit* caster, int spell, int x, int y, int time);
// The same without asking the game whether the cell takes the spell: a Fire Wall over obstacles (the game refuses the
// whole wall when one of its tiles is blocked). The caller keeps the cell inside the battlefield.
void cast_free_over(Battle& battle, ICombatUnit* caster, int spell, int x, int y);
// Moves {x, y} to the nearest cell where something of one tile fits, unchanged when it is free: the search the game
// places an added stack with. false when the battlefield is full.
bool nearest_free_cell(ICombat* combat, int& x, int& y);
// cast_free_at without the caster's cast animation, for a spell carried by something else than the gesture of the hero
// (the shots of a Ballista).
bool fire_spell_at(Battle& battle, ICombatUnit* caster, int spell, int x, int y);
// Walks out of turn are planned then run, so that the log line of a trigger comes before them.
// The walk of the stack to the cell, starting at `time` (stacks given the same one move together): nullptr when it
// cannot get there.
ICombatCommand* plan_walk(Battle& battle, ICombatUnit* unit, int x, int y, int time);
// Above 0 while an action below that keeps the ATB runs (walk, shot, hit, special ability): no good morale roll succeeds
// then, as its bonus would be lost and only its effect would play (events/CombatHooks.cpp).
extern int actions_out_of_turn;
// The walk of the stack up to the target, which it then hits: nullptr when it cannot reach it.
ICombatCommand* plan_charge(Battle& battle, ICombatUnit* unit, ICombatUnit* target);
// Runs the planned walk of the stack, its ATB unchanged.
void run_walk(Battle& battle, ICombatUnit* unit, ICombatCommand* walk);
// The shooter shoots at the target out of turn (as the Elven Volley): no ATB.
void shoot(Battle& battle, ICombatUnit* shooter, ICombatUnit* target);
// The same without shooting: the attacker hits the target it stands next to.
void strike(Battle& battle, ICombatUnit* attacker, ICombatUnit* target);
// The hero's own attack on the target, out of turn: its ATB unchanged.
void hero_attack(Battle& battle, ICombatUnit* hero, ICombatUnit* target);
// The unit uses a special ability, its ATB unchanged: on itself (Warm-Up), or aimed at a target (Stormbolt; the game
// drops an aimed ability without one).
void use_ability(Battle& battle, ICombatUnit* unit, int spell, ICombatUnit* target = nullptr);
// An ability aimed at a cell (Gating): whether the game takes it there, and its use at that time, the ATB unchanged.
bool ability_fits(ICombatUnit* unit, int spell, int x, int y);
void use_ability_at(Battle& battle, ICombatUnit* unit, int spell, int x, int y, int time);
// The hero shouts a warcry, aimed at a stack for a targeted one, its ATB unchanged and without cost. The game plays the
// hero's gesture itself; cast_free does nothing with a warcry.
void warcry(Battle& battle, ICombatUnit* hero, int spell, ICombatUnit* target = nullptr);
// Takes the turn away from the unit that has just got it (in on_turn): its ATB is left at the value, below 1.
void skip_turn(Battle& battle, ICombatUnit* unit, float atb);
// The creature takes the defend stance, until its next turn, its ATB unchanged and without a line in the combat log.
void take_defend_stance(Battle& battle, ICombatUnit* unit);
// The whole Defend order, out of turn: the stance, and the creature spends the turn it was waiting with (the game's log
// line, and its good morale roll).
void order_defend(Battle& battle, ICombatUnit* unit);
// The turn the unit has just spent was a Wait (in on_turn_end, events/CombatHooks.cpp).
bool turn_was_wait(ICombatUnit* unit);
// A new stack of the army, returned at once (nullptr when the field has no room). x, y = -1: any free cell of the column
// or row. summoned = gone after the combat. A summoned stack appears with the game's gating effect. appear_at, for a
// stack that gets a visual of its own: no gating effect, the stack shows at that combat time.
ICombatUnit* add_stack(Battle& battle, ICombatArmy* army, int type, int count, int x, int y, const std::string& name,
	bool summoned, int appear_at = 0);
// The same with a new script name, in the column `offset` from the side's end of the battlefield, on any free row.
ICombatUnit* add_stack_at_side(Battle& battle, int side, int type, int count, int offset, bool summoned);
void remove_unit(ICombatUnit* unit);
// A stack of `type` in place of the army stack, with its size and on its cell, for this combat only: nullptr when it
// could not be added. The army keeps the replaced stack, less what the new one loses.
ICombatUnit* upgrade_for_combat(Battle& battle, ICombatArmy* army, ICombatUnit* unit, int type, const std::string& name);
// At the end of the combat, the army counts the survivors of the creature `stand_in` as those of its stack `replaced`
// (events/CombatHooks.cpp).
void stands_in_for(ICreature* stand_in, ICreature* replaced);
// The time the add creature command shows its stack at, 0 = the game's own (add_stack)
void stack_appears_at(int time);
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
// The hero is a Knight or a Saint (Haven), a Mountain Lord or a Runemage (Fortress): tells apart the specializations
// that other factions share.
bool is_haven(IHero* hero);
bool is_fortress(IHero* hero);
bool is_academy(IHero* hero);
bool is_inferno(IHero* hero);
bool is_necropolis(IHero* hero);
bool is_stronghold(IHero* hero);
// Faction of the creature of the stack, as the game numbers the towns (TOWN_FORTRESS).
int creature_town(ICombatUnit* unit);
const int TOWN_NECROPOLIS = 7;
const int TOWN_FORTRESS = 9;
const int TOWN_INFERNO = 8;
// The ICombatStack of a creature stack: its army stack, whether it defends...
ICombatStack* combat_stack_of(ICombatUnit* unit);
// The war machine of the side, nullptr without one.
ICombatUnit* side_war_machine(ICombatArmy* army, int type);
const int WAR_MACHINE_FIRST_AID_TENT = 3;
// The ballista of the side, nullptr without one.
ICombatUnit* side_ballista(ICombatArmy* army);
// An enemy stands next to the unit: a shooter cannot shoot then.
bool enemy_adjacent(ICombatUnit* unit);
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
