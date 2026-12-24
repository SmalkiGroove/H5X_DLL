#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroClasses.h"
#include "combat/CombatActions.h"
#include "patches/LuaScript.h"
#include "events/Events.h"

// The actions and queries of the combat effects (CombatActions.h). No patch: the actions call the functions the
// game itself uses for the same thing.

// Summon columns: the offset from the hero's end of the battlefield (the Lua SummonCreatureSideOffset)
static const int first_column = 2;
static const int last_column = 15;
static const int WAR_MACHINE_BALLISTA = 1;

struct EngineString { const char* begin; const char* end; const char* capacity; };

static EngineString engine_view(const std::string& text) {
	const char* end = text.c_str() + text.size();
	return { text.c_str(), end, end };
}

// --- spell casts, as func_CheckVesselOfElrath (0x00BBEDA0) ---

// {caster object, spell ID, vector of targets}: the request of a cast, also the result of an ability
struct SpellRequest { int* object; int spell; void* begin; void* end; void* capacity; };
struct SpellContext { unsigned char bytes[0x3C]; };

static const int* const no_cell = (const int*)0x00F78138;
// al = the spell can be cast on this
typedef char(__fastcall* CanCastFn)(int, SpellRequest*, int* caster, int* target, int, const int* cell,
	const int* cell2, int, int);
static const CanCastFn can_cast = (CanCastFn)0x00982010;
typedef void(__thiscall* SpellContextCtorFn)(SpellContext*, SpellRequest*, int* caster, int* target, int* cell,
	const int* cell2, float multiplier);
static const SpellContextCtorFn spell_context_ctor = (SpellContextCtorFn)0x004E6570;
typedef void(__thiscall* SpellContextDtorFn)(SpellContext*);
static const SpellContextDtorFn spell_context_dtor = (SpellContextDtorFn)0x00988C10;
// Returns the time the cast ends at
typedef int(__fastcall* CastSpellFn)(SpellContext*, int time, int, int, int);
static const CastSpellFn cast_spell = (CastSpellFn)0x0097D7B0;
typedef void(__thiscall* ReleaseRequestFn)(SpellRequest*);
static const ReleaseRequestFn release_request = (ReleaseRequestFn)0x0041A3C0;
// The unit's mana cost of the requested spell (func_ComputeUnitManaCost)
typedef int(__fastcall* ManaCostFn)(SpellRequest*, int* unit, int);
static const ManaCostFn compute_mana_cost = (ManaCostFn)0x009781E0;

// The attack of a combat hero, as its command runs it: ecx = time, edx = the hero's ICombatHeroInterface (not the
// unit). Returns the time it ends at.
typedef int(__fastcall* HeroAttackFn)(int time, int* hero, int* target, int, int kind, int);
static const HeroAttackFn hero_attack_func = (HeroAttackFn)0x008CFB50;

// The cell of a new stack, as the add creature command picks it: out = the cell {x, y} or the nearest free one of the
// creature's size (-1 = any column / row), with the combat's random generator among equals. al = a cell was found.
typedef char(__fastcall* FreeCellFn)(int* out, ICombat* combat, int x, int y, int creature);
static const FreeCellFn find_free_cell = (FreeCellFn)0x00B3FB50;

// The stance of a creature (flag +0xCD of the complete object, with its effects): returns the time it ends at
typedef int(__thiscall* DefendStanceFn)(char* creature, int time);
static const DefendStanceFn defend_stance = (DefendStanceFn)0x008A65E0;

// --- shots and hits, as the Elven Volley (0x00BC0CB0) ---

struct UnitList { ICombatUnit** begin; ICombatUnit** end; ICombatUnit** capacity; };
// Every listed unit attacks the target. kind = spell shown as the source (0 = a plain attack). Returns the end time.
typedef int(__fastcall* AttackTargetFn)(int time, UnitList* attackers, int* target, int, int ranged, int kind, int x,
	int y);
static const AttackTargetFn attack_target = (AttackTargetFn)0x00A68740;

// A special (MAGIC_SCHOOL_SPECIAL) ability, as the script command does: ecx = ability, edx = unit, the target unit of an
// aimed one and its cell (the unit's own otherwise); returns the time it ends at
typedef int(__fastcall* UseAbilityFn)(int spell, int* unit, int* target, int* cell, int time, int* context,
	SpellRequest* result);
static const UseAbilityFn use_ability_func = (UseAbilityFn)0x00984A00;

// A warcry, as the script command runs it (0x004E0E59): ecx = spell, edx = hero unit; returns the time it ends at
typedef int(__fastcall* WarcryFn)(int spell, int* unit, int* target, int* cell, int time, int* context);
static const WarcryFn warcry_func = (WarcryFn)0x009BE6C0;

// --- walks, as lua_commandMove (0x005661F0) and lua_commandMoveAttack (0x00566300) build them ---

// A command moving the unit to the cell, then hitting the target when there is one. nullptr when there is no path.
// (ecx, edx unused)
typedef int*(__fastcall* BuildMoveFn)(int, int, int time, ICombat* combat, int* unit, int* target, int, const int* cell,
	int, int, int mode, int);
static const BuildMoveFn build_move = (BuildMoveFn)0x00C540C0;
static const int move_mode = 2;            // as the two script commands

// --- commands run directly ---

typedef void(__thiscall* AddCreatureCommandCtorFn)(void*, ICombatArmy**, int*, int*, int*, EngineString*, bool*, bool*);
static const AddCreatureCommandCtorFn add_creature_command_ctor = (AddCreatureCommandCtorFn)0x0056F690;
typedef void(__thiscall* RemoveUnitCommandCtorFn)(void*, ICombatUnit**);
static const RemoveUnitCommandCtorFn remove_unit_command_ctor = (RemoveUnitCommandCtorFn)0x004DD780;
typedef void(__thiscall* StringCtorFn)(EngineString*, const char*);
static const StringCtorFn engine_string_ctor = (StringCtorFn)0x00401AB0;
typedef void(__thiscall* AnimationCommandCtorFn)(void*, ICombatUnit**, int*, EngineString*, bool*);
static const AnimationCommandCtorFn animation_command_ctor = (AnimationCommandCtorFn)0x0056F630;
static const int animation_one_shot = 3;   // the Lua ONESHOT

typedef ICombatUnit*(__thiscall* CurrentUnitFn)(int*, int);

static int summon_count;   // for the script names of add_stack_at_side

int actions_out_of_turn = 0;
struct OutOfTurn {
	OutOfTurn() { actions_out_of_turn++; }
	~OutOfTurn() { actions_out_of_turn--; }
};

int Battle::start() const {
	int animation = combat->animation_end();
	return animation > time ? animation : time;
}

int Battle::random(int range) const {
	return range > 1 ? combat->random_generator()->random(range) : 0;
}

static void ends_at(Battle& battle, int time) {
	if (time > battle.time) battle.time = time;
}

// The damage of a spell or an ability is only queued: applied here, as the script cast does (0x004E0EBA)
static void apply_damages(Battle& battle) {
	ends_at(battle, battle.combat->damage_receiver()->flush());
}

// A hero casting a spell or using an ability plays the cast animation, and the effect follows the start of the gesture
// (the delay of the mod's Lua scripts). Several casts of one hero within a gesture share it. Returns the time of the
// effect: the given one for any other unit.
static const int cast_delay = 500;         // milliseconds
static const int gesture_length = 1500;    // milliseconds
struct Gesture { ICombatUnit* hero; int time; };
static PerCombat<Gesture> last_gesture;

static int hero_cast_gesture(ICombatUnit* caster, int time) {
	if (!caster->hero_interface()) return time;
	Gesture& last = last_gesture.value;
	if (last.hero != caster || time < last.time || time >= last.time + gesture_length) {
		last = { caster, time };
		static const std::string name = "cast";
		EngineString animation = engine_view(name);
		caster->animate(time, &animation);
	}
	return time + cast_delay;
}

// check_cell: the cell the game validates (no_cell for a spell on a unit or a mass spell, nullptr = no validation);
// cell: the cell of the cast
static bool cast(Battle& battle, ICombatUnit* caster, int spell, ICombatUnit* target, const int* check_cell, int* cell,
	int time, bool gesture = true) {
	SpellRequest request = { nullptr, spell, nullptr, nullptr, nullptr };
	if (check_cell && !can_cast(0, &request, (int*)caster, (int*)target, 0, check_cell, no_cell, 0, 0)) {
		release_request(&request);
		return false;
	}
	SpellContext context;
	spell_context_ctor(&context, &request, (int*)caster, (int*)target, cell, no_cell, 1.0f);
	release_request(&request);
	ends_at(battle, cast_spell(&context, gesture ? hero_cast_gesture(caster, time) : time, 0, 0, 0));
	spell_context_dtor(&context);
	apply_damages(battle);
	return true;
}

bool cast_free(Battle& battle, ICombatUnit* caster, int spell, ICombatUnit* target) {
	return cast_free(battle, caster, spell, target, battle.start());
}

bool cast_free(Battle& battle, ICombatUnit* caster, int spell, ICombatUnit* target, int time) {
	int cell[4] = { no_cell[0], no_cell[1] };
	if (target) target->position(cell);
	return cast(battle, caster, spell, target, no_cell, cell, time);
}

int spell_cost(ICombatUnit* caster, int spell) {
	SpellRequest request = { nullptr, spell, nullptr, nullptr, nullptr };
	int cost = compute_mana_cost(&request, (int*)caster, 0);
	release_request(&request);
	return cost;
}

bool cast_free_at(Battle& battle, ICombatUnit* caster, int spell, int x, int y) {
	return cast_free_at(battle, caster, spell, x, y, battle.start());
}

bool cast_free_at(Battle& battle, ICombatUnit* caster, int spell, int x, int y, int time) {
	int cell[4] = { x, y };
	return cast(battle, caster, spell, nullptr, cell, cell, time);
}

bool fire_spell_at(Battle& battle, ICombatUnit* caster, int spell, int x, int y) {
	int cell[4] = { x, y };
	return cast(battle, caster, spell, nullptr, cell, cell, battle.start(), false);
}

void cast_free_over(Battle& battle, ICombatUnit* caster, int spell, int x, int y) {
	int cell[4] = { x, y };
	cast(battle, caster, spell, nullptr, nullptr, cell, battle.start());
}

bool nearest_free_cell(ICombat* combat, int& x, int& y) {
	int cell[2] = { x, y };
	if (!find_free_cell(cell, combat, x, y, CREATURE_PEASANT)) return false;     // any creature of one tile
	x = cell[0];
	y = cell[1];
	return true;
}

static ICombatCommand* plan(Battle& battle, ICombatUnit* unit, ICombatUnit* target, const int* cell, int time) {
	int* command = build_move(0, 0, time, battle.combat, (int*)unit, (int*)target, 0, cell, 0, 0, move_mode, 0);
	if (!command || (((unsigned char*)command)[7] & 0x80)) return nullptr;
	return (ICombatCommand*)command;
}

ICombatCommand* plan_walk(Battle& battle, ICombatUnit* unit, int x, int y, int time) {
	int cell[4] = { x, y };
	return plan(battle, unit, nullptr, cell, time);
}

ICombatCommand* plan_charge(Battle& battle, ICombatUnit* unit, ICombatUnit* target) {
	int cell[4] = { 0 };
	target->position(cell);
	return plan(battle, unit, target, cell, battle.start());
}

// The command refuses a unit whose ATB is low: full ATB for the walk, then its own back.
void run_walk(Battle& battle, ICombatUnit* unit, ICombatCommand* walk) {
	float atb = unit->atb();
	unit->set_atb(atb_full);
	OutOfTurn out_of_turn;
	walk->execute();
	walk->destroy();
	unit->set_atb(atb);
	ends_at(battle, battle.combat->animation_end());
}

static void attack(Battle& battle, ICombatUnit* attacker, ICombatUnit* target, bool ranged) {
	ICombatUnit* list[1] = { attacker };
	UnitList attackers = { list, list + 1, list + 1 };
	int cell[4] = { 0 };
	target->position(cell);
	OutOfTurn out_of_turn;
	ends_at(battle, attack_target(battle.start(), &attackers, (int*)target, 0, ranged, 0, cell[0], cell[1]));
}

void shoot(Battle& battle, ICombatUnit* shooter, ICombatUnit* target) {
	attack(battle, shooter, target, true);
}

void strike(Battle& battle, ICombatUnit* attacker, ICombatUnit* target) {
	attack(battle, attacker, target, false);
}

void hero_attack(Battle& battle, ICombatUnit* hero, ICombatUnit* target) {
	int* attacker = hero->hero_interface();
	if (!attacker) return;
	float atb = hero->atb();
	OutOfTurn out_of_turn;
	ends_at(battle, hero_attack_func(battle.start(), attacker, (int*)target, 0, 0, 0));
	apply_damages(battle);
	hero->set_atb(atb);
}

void use_ability(Battle& battle, ICombatUnit* unit, int spell, ICombatUnit* target) {
	int cell[4] = { 0 };
	(target ? target : unit)->position(cell);
	float atb = unit->atb();
	SpellRequest result = { nullptr, 0, nullptr, nullptr, nullptr };
	OutOfTurn out_of_turn;
	int time = hero_cast_gesture(unit, battle.start());
	ends_at(battle, use_ability_func(spell, (int*)unit, (int*)target, cell, time, nullptr, &result));
	release_request(&result);
	apply_damages(battle);
	unit->set_atb(atb);
}

// As the ability's executor validates it (0x00984A8D): its own flags, and a cell to write
bool ability_fits(ICombatUnit* unit, int spell, int x, int y) {
	int cell[4] = { x, y };
	int other_cell[4] = { 0 };
	SpellRequest request = { nullptr, spell, nullptr, nullptr, nullptr };
	bool fits = can_cast(0, &request, (int*)unit, nullptr, 0, cell, other_cell, 1, 1) != 0;
	release_request(&request);
	return fits;
}

void use_ability_at(Battle& battle, ICombatUnit* unit, int spell, int x, int y, int time) {
	int cell[4] = { x, y };
	float atb = unit->atb();
	SpellRequest result = { nullptr, 0, nullptr, nullptr, nullptr };
	OutOfTurn out_of_turn;
	ends_at(battle, use_ability_func(spell, (int*)unit, nullptr, cell, hero_cast_gesture(unit, time), nullptr, &result));
	release_request(&result);
	apply_damages(battle);
	unit->set_atb(atb);
}

void warcry(Battle& battle, ICombatUnit* hero, int spell, ICombatUnit* target) {
	int cell[4] = { 0 };
	(target ? target : hero)->position(cell);
	float atb = hero->atb();
	OutOfTurn out_of_turn;
	ends_at(battle, warcry_func(spell, (int*)hero, (int*)target, cell, battle.start(), nullptr));
	apply_damages(battle);
	hero->set_atb(atb);
}

void skip_turn(Battle& battle, ICombatUnit* unit, float atb) {
	battle.combat->mark_turns_changed();
	unit->set_atb(atb);
	battle.combat->reorder_turns();
}

void take_defend_stance(Battle& battle, ICombatUnit* unit) {
	char* complete = (char*)combat_stack_of(unit) - CombatStack_subobject_offset;
	ends_at(battle, defend_stance(complete, battle.start()));
}

// From a full ATB, as the script command does (CSetATBValue then CDefendCreatureCmd)
void order_defend(Battle& battle, ICombatUnit* unit) {
	unit->set_atb(atb_full);
	unit->defend_order(battle.start());
	ends_at(battle, battle.combat->animation_end());
}

ICombatUnit* add_stack(Battle& battle, ICombatArmy* army, int type, int count, int x, int y, const std::string& name,
	bool summoned, int appear_at) {
	void* memory = (void*)engine_alloc(0x30);
	if (!memory) return nullptr;
	std::vector<ICombatUnit*> before;
	{
		SideUnits units(army);
		for (int i = 0; i < units.size(); i++) before.push_back(units[i]);
	}
	EngineString script_name = engine_view(name);
	int position[2] = { x, y };
	bool temporary = summoned;              // the Lua passes 1 to SummonCreature and nil (false) to AddCreature
	bool effect = summoned && !appear_at;
	add_creature_command_ctor(memory, &army, &type, &count, position, &script_name, &temporary, &effect);
	ICombatCommand* command = (ICombatCommand*)memory;
	stack_appears_at(appear_at);
	command->execute();
	stack_appears_at(0);
	command->destroy();

	SideUnits units(army);
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (!unit || !is_creature(unit) || unit->is_dead() || creature_type(unit) != type) continue;
		bool known = false;
		for (ICombatUnit* old : before) known = known || old == unit;
		if (!known) return unit;
	}
	writeLog(ERRROR, "CombatActions: no room for " + std::to_string(count) + " of creature " + std::to_string(type));
	return nullptr;
}

ICombatUnit* add_stack_at_side(Battle& battle, int side, int type, int count, int offset, bool summoned) {
	std::string name = "side-" + std::to_string(side) + "_creature-" + std::to_string(type) + "_dll"
		+ std::to_string(++summon_count);
	int x = side == 0 ? first_column + offset : last_column - offset;
	writeLog(INFO, "CombatActions: " + std::string(summoned ? "summon " : "add ") + std::to_string(count)
		+ " of creature " + std::to_string(type) + " for side " + std::to_string(side));
	return add_stack(battle, battle.combat->army(side), type, count, x, -1, name, summoned);
}

void remove_unit(ICombatUnit* unit) {
	void* memory = (void*)engine_alloc(0x10);
	if (!memory) return;
	remove_unit_command_ctor(memory, &unit);
	ICombatCommand* command = (ICombatCommand*)memory;
	command->execute();
	command->destroy();
}

ICombatStack* combat_stack_of(ICombatUnit* unit) {
	return (ICombatStack*)unit->combat_stack();
}

static ICreature* creature_of(ICombatUnit* unit) {
	return combat_stack_of(unit)->creature();
}

int creature_town(ICombatUnit* unit) {
	return get_creature_town((int*)creature_of(unit));
}

ICombatUnit* upgrade_for_combat(Battle& battle, ICombatArmy* army, ICombatUnit* unit, int type, const std::string& name) {
	int cell[4] = { 0 };
	unit->position(cell);
	int count = unit->count();
	ICreature* replaced = creature_of(unit);
	remove_unit(unit);
	ICombatUnit* upgraded = add_stack(battle, army, type, count, cell[0], cell[1], name, false);
	if (upgraded) stands_in_for(creature_of(upgraded), replaced);
	return upgraded;
}

void play_animation(ICombatUnit* unit, const char* name) {
	void* memory = (void*)engine_alloc(0x24);
	if (!memory) return;
	EngineString animation;
	engine_string_ctor(&animation, name);
	int action = animation_one_shot;
	bool flag = true;                       // as lua_playAnimation
	animation_command_ctor(memory, &unit, &action, &animation, &flag);
	engine_free((void*)animation.begin);
	ICombatCommand* command = (ICombatCommand*)memory;
	command->execute();
	command->destroy();
}

std::string unit_name(ICombat* combat, ICombatUnit* unit) {
	ICombatUnitNames* names = combat->unit_names();
	char** name = names ? names->name((int*)unit) : nullptr;
	return name && name[0] ? std::string(name[0], name[1]) : std::string();
}

typedef int*(__thiscall* GetDataFn)(int*);

int war_machine_type(ICombatUnit* unit) {
	int* machine = unit->war_machine();
	if (!machine || engine_object_released(machine)) return 0;
	int* data = ((GetDataFn)(*(int**)machine)[0])(machine);
	return data ? data[0x1C / 4] : 0;
}

bool is_creature(ICombatUnit* unit) {
	return unit->combat_stack() && !war_machine_type(unit);
}

int creature_type(ICombatUnit* unit) {
	return ((ICombatStack*)unit->combat_stack())->creature()->type_id;
}

int creature_family(ICombatUnit* unit) {
	return ((ICombatStack*)unit->combat_stack())->creature()->base_type_id();
}

std::vector<ICombatUnit*> creature_stacks(ICombatArmy* army) {
	std::vector<ICombatUnit*> stacks;
	SideUnits units(army);
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (unit && is_creature(unit) && !unit->is_dead()) stacks.push_back(unit);
	}
	return stacks;
}

ICombatUnit* side_war_machine(ICombatArmy* army, int type) {
	SideUnits units(army);
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (unit && war_machine_type(unit) == type) return unit;
	}
	return nullptr;
}

ICombatUnit* side_ballista(ICombatArmy* army) {
	return side_war_machine(army, WAR_MACHINE_BALLISTA);
}

// a unit of size n covers x-n+1..x, y-n+1..y
bool enemy_adjacent(ICombatUnit* unit) {
	int cell[4] = { 0 };
	unit->position(cell);
	int size = unit->size();
	SideUnits enemies(unit->enemy_side());
	for (int i = 0; i < enemies.size(); i++) {
		ICombatUnit* enemy = enemies[i];
		if (!enemy || enemy->hero_interface() || enemy->spawn() || enemy->is_dead()) continue;
		int other[4] = { 0 };
		enemy->position(other);
		int width = enemy->size();
		if (other[0] - width + 1 <= cell[0] + 1 && other[0] >= cell[0] - size &&
			other[1] - width + 1 <= cell[1] + 1 && other[1] >= cell[1] - size) return true;
	}
	return false;
}

int side_of(ICombat* combat, ICombatArmy* army) {
	return army == combat->army(0) ? 0 : 1;
}

bool is_hero_named(IHero* hero, const char* name) {
	const char** script_name = hero->script_name();
	return script_name && script_name[0] && std::string(script_name[0], script_name[1]) == name;
}

typedef void(__thiscall* ArmyUnitsFn)(ICombatArmy*, int*);

SideUnits::SideUnits(ICombatArmy* side) : list{ 0, 0, 0 } {
	if (side) ((ArmyUnitsFn)(*(int**)side)[0x64 / 4])(side, list);
}

SideUnits::~SideUnits() {
	if (list[0]) engine_free((void*)list[0]);
}

ICombatUnit* SideUnits::operator[](int index) const {
	char* object = ((char**)list[0])[index];
	if (!object || !*(int*)(object + 4)) return nullptr;
	return (ICombatUnit*)(object + 4 + *(int*)(*(int*)(object + 4) + 8));
}

std::vector<ICombatUnit*> creature_stacks(ICombatArmy* army, int family) {
	std::vector<ICombatUnit*> stacks;
	for (ICombatUnit* unit : creature_stacks(army)) {
		if (creature_family(unit) == family) stacks.push_back(unit);
	}
	return stacks;
}

bool is_haven(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_HAVEN_MIGHT || hero_class == HERO_CLASS_HAVEN_MAGIC;
}

bool is_fortress(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_FORTRESS_MIGHT || hero_class == HERO_CLASS_FORTRESS_MAGIC;
}

bool is_academy(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_ACADEMY_MIGHT || hero_class == HERO_CLASS_ACADEMY_MAGIC;
}

bool is_inferno(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_INFERNO_MIGHT || hero_class == HERO_CLASS_INFERNO_MAGIC;
}

bool is_necropolis(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_NECROPOLIS_MIGHT || hero_class == HERO_CLASS_NECROPOLIS_MAGIC;
}

bool is_stronghold(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_STRONGHOLD_MIGHT || hero_class == HERO_CLASS_STRONGHOLD_MAGIC;
}

bool hero_side(ICombat* combat, int side, HeroSide& own) {
	ICombatArmy* army = combat->army(side);
	if (!army) return false;
	own = { side, army, side_hero(army), side_hero_unit(army) };
	return own.hero && own.hero_unit;
}
