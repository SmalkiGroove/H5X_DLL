#include "pch.h"
#include "adventure/AdventureActions.h"
#include "patches/LuaScript.h"
#include "structs/Combat.h"
#include "types/Creatures.h"
#include "types/HeroClasses.h"
#include "types/Spells.h"
#include <algorithm>
#include <string>

typedef void(__thiscall* AddPrimaryStatFn)(int*, int, int);
// NWorld::CHero (= IHero - 0x1C): adds to a primary stat and shows the flying sign, the path of the game's skill grants
static AddPrimaryStatFn add_primary_stat = (AddPrimaryStatFn)0x00B4CBC0;

// 0x004BD4D0 (__fastcall(factory, {creature, count})): a new army stack
typedef int*(__fastcall* CreateStackFn)(int* factory, int* creature_and_count);
// Engine smart pointer: take and release a reference
typedef void(__thiscall* HoldObjectFn)(int** holder, int* object);
typedef void(__fastcall* ReleaseObjectFn)(int** holder);
// Army functions (__fastcall(army, creature, ...)): the count of a creature, and taking creatures from the stacks
typedef int(__fastcall* ArmyCountFn)(int* army, int creature);
typedef void(__fastcall* ArmyRemoveFn)(int* army, int creature, int count, int slot);

static CreateStackFn create_stack = (CreateStackFn)0x004BD4D0;
static HoldObjectFn hold_object = (HoldObjectFn)0x00420AC0;
static ReleaseObjectFn release_object = (ReleaseObjectFn)0x00434460;
static ArmyCountFn army_count = (ArmyCountFn)0x0045A390;
static ArmyRemoveFn army_remove = (ArmyRemoveFn)0x0045A440;

// The spells of each school (light, dark, natural, destructive) by circle: 1 of circle 1, 2 of circle 2, then 3 each
static const int school_spells[4][12] = {
	{ SPELL_BLESS, SPELL_HASTE, SPELL_STONESKIN, SPELL_BLOODLUST, SPELL_DEFLECT_ARROWS, SPELL_DISPEL, SPELL_BLADE_BARRIER,
		SPELL_DIVINE_VENGEANCE, SPELL_BLIND, SPELL_HOLY_WORD, SPELL_CELESTIAL_SHIELD, SPELL_RESURRECT },
	{ SPELL_CURSE, SPELL_SLOW, SPELL_DISRUPTING_RAY, SPELL_PLAGUE, SPELL_WEAKNESS, SPELL_SORROW, SPELL_TELEPORT,
		SPELL_ANIMATE_DEAD, SPELL_VAMPIRISM, SPELL_UNHOLY_WORD, SPELL_BERSERK, SPELL_PHANTOM },
	{ SPELL_WASP_SWARM, SPELL_LAND_MINE, SPELL_ARCANE_CRYSTAL, SPELL_FORGETFULNESS, SPELL_REGENERATION,
		SPELL_SUMMON_ELEMENTALS, SPELL_ANTI_MAGIC, SPELL_EARTHQUAKE, SPELL_SUMMON_HIVE, SPELL_METEOR_SHOWER,
		SPELL_CONJURE_PHOENIX, SPELL_HYPNOTIZE },
	{ SPELL_MAGIC_ARROW, SPELL_LIGHTNING_BOLT, SPELL_ICE_BOLT, SPELL_STONE_SPIKES, SPELL_FIREBALL, SPELL_FROST_RING,
		SPELL_MAGIC_FIST, SPELL_CHAIN_LIGHTNING, SPELL_FIREWALL, SPELL_DEEP_FREEZE, SPELL_IMPLOSION, SPELL_ARMAGEDDON },
};
static const int circle_start[6] = { 0, 1, 3, 6, 9, 12 };

// Artifacts.xdb entry (__fastcall(id)): +0x24 type (0 minor, 1 major, 2 relic), +0x3C CanBeGeneratedToSell
typedef const char*(__fastcall* ArtifactInfoFn)(int id);
// Ctors of NWorld commands: give an artifact (0x1C bytes), create a caravan (0x2C bytes)
typedef void(__thiscall* ArtifactCommandFn)(int* command, int** world, int** hero, int* artifact, bool* bound);
typedef void(__thiscall* CaravanCommandFn)(int* command, int** world, int* player, char** name,
	unsigned* destination, unsigned* source, int* zero);
// Army function (__fastcall(army, stack, slot)): the stack joins the army
typedef char(__fastcall* ArmyAddFn)(int* army, int* stack, int slot);
// Lookup in a town's buildings (thiscall(out {node, map}, &name)); the level is at node + 0x14
typedef void(__thiscall* FindBuildingFn)(int* buildings, int** found, char** name);

static ArtifactInfoFn artifact_info = (ArtifactInfoFn)0x008481D0;
static ArtifactCommandFn artifact_command = (ArtifactCommandFn)0x004E95A0;
static CaravanCommandFn caravan_command = (CaravanCommandFn)0x005E9A00;
static ArmyAddFn army_add = (ArmyAddFn)0x0045A520;
static FindBuildingFn find_building = (FindBuildingFn)0x004341F0;

// 0x00AFA010 (__fastcall(world, hero object, bonuses)): the flying signs of battle bonuses, one "+N" with its icon for
// each value that isn't 0, in the order of BattleBonus
typedef void(__fastcall* BonusSignsFn)(int* world, int* object, const int* bonuses);
static BonusSignsFn bonus_signs = (BonusSignsFn)0x00AFA010;

// The army of a map object, as the script AddObjectCreatures looks it up. A caravan has no army owner: it is read through
// another of its methods. 0x005C0710 takes the object in esi.
static int game_object_army = 0x005C0710;

static __declspec(naked) int* __fastcall object_army(int* object) {
	__asm
	{
		push esi
		mov esi, ecx
		call [game_object_army]
		pop esi
		ret
	}
}

static const int artifact_table_size = 255;

// __fastcall(level): the experience total of a level, INT_MAX above the table
typedef int(__fastcall* LevelExperienceFn)(int level);
static LevelExperienceFn level_experience = (LevelExperienceFn)0x00B4C6B0;
static const int max_hero_level = 40;

// The game's RTTI cast (__RTDynamicCast) and the type descriptors it takes
typedef void*(__cdecl* DynamicCastFn)(void* object, int offset, void* from_type, void* to_type, int is_reference);
static DynamicCastFn dynamic_cast_fn = (DynamicCastFn)0x00D119FC;
static void* const object_base_type = (void*)0x00F272C0;          // CObjectBase
static void* const dwelling_shared_type = (void*)0x00F28EE4;      // NDb::SAdvMapDwellingShared

int creature_tier(int creature) {
	return get_creature_data(creature)[0x8C / 4];
}

int creature_faction(int creature) {
	return get_creature_data(creature)[0x98 / 4];
}

int base_creature(int creature) {
	int base = get_creature_data(creature)[0x100 / 4];
	return base ? base : creature;
}

int faction_creature(int faction, int tier) {
	static const int bases[8][7] = {
		{ CREATURE_PEASANT, CREATURE_ARCHER, CREATURE_FOOTMAN, CREATURE_GRIFFIN, CREATURE_PRIEST, CREATURE_CAVALIER,
			CREATURE_ANGEL },
		{ CREATURE_BLADE_JUGGLER, CREATURE_PIXIE, CREATURE_WOOD_ELF, CREATURE_DRUID, CREATURE_UNICORN, CREATURE_TREANT,
			CREATURE_GREEN_DRAGON },
		{ CREATURE_GREMLIN, CREATURE_STONE_GARGOYLE, CREATURE_IRON_GOLEM, CREATURE_MAGI, CREATURE_GENIE,
			CREATURE_RAKSHASA, CREATURE_GIANT },
		{ CREATURE_SCOUT, CREATURE_WITCH, CREATURE_MINOTAUR, CREATURE_RIDER, CREATURE_MATRON, CREATURE_HYDRA,
			CREATURE_DEEP_DRAGON },
		{ CREATURE_SKELETON, CREATURE_WALKING_DEAD, CREATURE_MANES, CREATURE_VAMPIRE, CREATURE_LICH,
			CREATURE_BLACK_KNIGHT, CREATURE_WIGHT },
		{ CREATURE_FAMILIAR, CREATURE_DEMON, CREATURE_HELL_HOUND, CREATURE_SUCCUBUS, CREATURE_NIGHTMARE,
			CREATURE_PIT_FIEND, CREATURE_DEVIL },
		{ CREATURE_DEFENDER, CREATURE_AXE_FIGHTER, CREATURE_BROWLER, CREATURE_BEAR_RIDER, CREATURE_RUNE_MAGE,
			CREATURE_THANE, CREATURE_FIRE_DRAGON },
		{ CREATURE_GOBLIN, CREATURE_SHAMAN, CREATURE_ORC_WARRIOR, CREATURE_CENTAUR, CREATURE_ORCCHIEF_BUTCHER,
			CREATURE_WYVERN, CREATURE_CYCLOP },
	};
	return faction < 3 || faction > 10 || tier < 1 || tier > 7 ? 0 : bases[faction - 3][tier - 1];
}

int worn_artifacts_of_class(IHero* hero, ArtifactClass artifact_class) {
	int count = 0;
	for (int id = 1; id < artifact_table_size; id++) {
		if (*(const int*)(artifact_info(id) + 0x24) == artifact_class)
			count += count_equipped_artifact(hero->inventory(), id);
	}
	return count;
}

int owned_dwellings(IWorld* world, IPlayer* player) {
	int count = 0;
	int player_id = player->id();
	Objects_vtable** objects = (Objects_vtable**)world->instance->get_objects((int*)world);
	for (int index = 0;; index++) {
		int* floor = world->floor(index);
		if (!engine_object_alive(floor)) break;
		struct Entries { MapEntry_vtable*** begin; MapEntry_vtable*** end; };
		Entries* entries = (Entries*)(*(MapFloor_vtable**)floor)->get_objects(floor);
		for (MapEntry_vtable*** entry = entries->begin; entry != entries->end; ++entry) {
			int* object = (int*)*entry;
			if (!engine_object_alive(object)) continue;
			void* shared = (**entry)->get_shared(object);
			if (!shared || !dynamic_cast_fn(shared, 0, object_base_type, dwelling_shared_type, 0)) continue;
			// The owner is read through the object found by its name, as the script GetObjectOwner does
			IMapObject* named = (IMapObject*)(*objects)->find((int*)objects, (char**)(**entry)->get_name(object));
			if (!engine_object_alive((int*)named)) continue;
			int* owner = named->instance->get_army_owner((int*)named);
			if (owner && (*(ArmyOwner_vtable**)owner)->get_player_id(owner) == player_id) count++;
		}
	}
	return count;
}

int losses_value(const CombatResultSide& side) {
	int value = 0;
	for (const CombatResultStack& stack : side) {
		if (stack.died > 0) value += stack.died << creature_tier(stack.creature);
	}
	return value;
}

int hero_faction(IHero* hero) {
	switch (hero->hero_class()) {
	case HERO_CLASS_HAVEN_MIGHT: case HERO_CLASS_HAVEN_MAGIC: return 3;
	case HERO_CLASS_PRESERVE_MIGHT: case HERO_CLASS_PRESERVE_MAGIC: return 4;
	case HERO_CLASS_ACADEMY_MIGHT: case HERO_CLASS_ACADEMY_MAGIC: return 5;
	case HERO_CLASS_DUNGEON_MIGHT: case HERO_CLASS_DUNGEON_MAGIC: return 6;
	case HERO_CLASS_NECROPOLIS_MIGHT: case HERO_CLASS_NECROPOLIS_MAGIC: case HERO_CLASS_VAMPIRE_PRINCESS: return 7;
	case HERO_CLASS_INFERNO_MIGHT: case HERO_CLASS_INFERNO_MAGIC: return 8;
	case HERO_CLASS_FORTRESS_MIGHT: case HERO_CLASS_FORTRESS_MAGIC: return 9;
	case HERO_CLASS_STRONGHOLD_MIGHT: case HERO_CLASS_STRONGHOLD_MAGIC: return 10;
	case HERO_CLASS_BATTLE_COMMANDER: {      // Darkstorm (Dungeon) and Tazar (Fortress)
		const char** name = hero->script_name();
		return std::string(name[0], name[1]) == "Darkstorm" ? 6 : 9;
	}
	default: return 0;
	}
}

// Runs a command built in a local buffer, then releases what it holds
static bool run_command(int* command) {
	Command_vtable* table = *(Command_vtable**)command;
	bool done = table->execute(command) != 0;
	table->clear(command);
	return done;
}

// The IAdvMapObject virtual base of an adventure map interface (vbptr at +4)
static IMapObject* advmap_object(int* object) {
	int* vbtable = *(int**)((char*)object + 4);
	return (IMapObject*)((char*)object + 4 + vbtable[2]);
}

static unsigned position_of(int* object) {
	IMapObject* map_object = advmap_object(object);
	return *(unsigned*)map_object->instance->get_position((int*)map_object);
}

// A new stack of the world, joining the army through `add`
template <typename Add>
static void add_new_stack(IWorld* world, int creature, int amount, Add add) {
	int creature_and_count[2] = { creature, amount };
	int* stack = create_stack(world->creature_factory(), creature_and_count);
	if (!stack) return;
	int* holder = nullptr;
	hold_object(&holder, stack);
	add(stack);
	release_object(&holder);
}

bool engine_object_alive(int* object) {      // 0x004E9280
	return object && !engine_object_released(object);
}

std::vector<IHero*> heroes_of(IPlayer* player) {
	IHero** end;
	IHero** begin = player->heroes(&end);
	std::vector<IHero*> heroes(begin, end);
	ITown** towns_end;
	for (ITown** town = player->towns(&towns_end); town != towns_end; ++town) {
		if (!engine_object_alive((int*)*town)) continue;
		IHero* hero = (*town)->garrison_hero();
		if (!engine_object_alive((int*)hero)) continue;
		if (std::find(heroes.begin(), heroes.end(), hero) == heroes.end()) heroes.push_back(hero);
	}
	return heroes;
}

IPlayer* owner_of(IWorld* world, IHero* hero) {
	for (int id = 1; id <= 8; id++) {
		IPlayer* player = world->player(id);
		if (!engine_object_alive((int*)player) || !player->is_active()) continue;
		std::vector<IHero*> heroes = heroes_of(player);
		if (std::find(heroes.begin(), heroes.end(), hero) != heroes.end()) return player;
	}
	return nullptr;
}

// An engine string built for one call
struct EngineString {
	char* range[3] = { nullptr, nullptr, nullptr };
	EngineString(const std::string& text) {
		make_engine_string(range, 0, text.c_str(), text.c_str() + text.size());
	}
	~EngineString() { engine_free(range[0]); }
	EngineString(const EngineString&) = delete;
};

// The variables table, nullptr when the world has none
static IVariables* variables_of(IWorld* world) {
	IVariables* table = world->variables();
	if (engine_object_alive((int*)table)) return table;
	writeLog(ERRROR, "Adventure: the game variables table is not available, effect state is not saved");
	return nullptr;
}

static std::string variable_name(IHero* hero, const char* key) {
	const char** script_name = hero->script_name();
	return "h5x:" + std::string(script_name[0], script_name[1]) + ":" + key;
}

int saved_value(IWorld* world, IHero* hero, const char* key) {
	IVariables* table = variables_of(world);
	if (!table) return 0;
	EngineString name(variable_name(hero, key));
	if (!table->instance->exists((int*)table, name.range)) return 0;
	const char** value = table->instance->get((int*)table, name.range);
	return atoi(std::string(value[0], value[1]).c_str());
}

void save_value(IWorld* world, IHero* hero, const char* key, int value) {
	IVariables* table = variables_of(world);
	if (!table) return;
	EngineString name(variable_name(hero, key));
	EngineString text(std::to_string(value));
	table->instance->set((int*)table, name.range, text.range);
}

bool duel_mode(IWorld* world) {
	IVariables* table = variables_of(world);
	if (!table) return false;
	EngineString name("h5x:duel");
	return table->instance->exists((int*)table, name.range) != 0;
}

void MapHero::add_stat(PrimaryStat stat, int amount) const {
	add_primary_stat((int*)hero - 0x1C / 4, stat, amount);
}

void MapHero::add_mana(int amount, bool over_max) const {
	int current = hero->current_mana();
	int mana = current + amount;
	if (!over_max) {
		int maximum = hero->mana_points();
		// Never takes away mana already above the maximum
		if (mana > maximum) mana = current > maximum ? current : maximum;
	}
	hero->set_current_mana(mana < 0 ? 0 : mana);
}

int MapHero::random(int range) const {
	IRandomGenerator* generator = (IRandomGenerator*)hero->random_generator();
	return generator && range > 0 ? generator->random(range) : 0;
}

int MapHero::new_ranks(const char* key, int mastery) const {
	int previous = saved(key);
	if (mastery <= previous) return -1;
	save(key, mastery);
	return previous;
}

int MapHero::army_creature_of(int creature) const {
	int family = base_creature(creature);
	ICreature** end;
	for (ICreature** slot = ((IArmy*)hero->army())->slots(&end); slot != end; ++slot) {
		if (!engine_object_alive((int*)*slot)) continue;
		if (base_creature((*slot)->type_id) == family) return (*slot)->type_id;
	}
	return 0;
}

int MapHero::creature_count(int creature) const {
	return army_count(hero->army(), creature);
}

void MapHero::add_creatures(int creature, int amount) const {
	if (amount <= 0) return;
	int joining = army_creature_of(creature);
	if (!joining) {
		ICreature** end;
		ICreature** slot = ((IArmy*)hero->army())->slots(&end);
		while (slot != end && *slot) ++slot;
		if (slot == end) return;
		joining = creature;
	}
	add_new_stack(world, joining, amount, [this](int* stack) { hero->add_stack(stack); });
}

void MapHero::add_exact_creatures(int creature, int amount) const {
	if (amount <= 0) return;
	if (creature_count(creature) == 0) {
		ICreature** end;
		ICreature** slot = ((IArmy*)hero->army())->slots(&end);
		while (slot != end && *slot) ++slot;
		if (slot == end) {
			add_creatures(creature, amount);
			return;
		}
	}
	add_new_stack(world, creature, amount, [this](int* stack) { hero->add_stack(stack); });
}

void MapHero::remove_creatures(int creature, int amount) const {
	army_remove(hero->army(), creature, amount, -1);
}

void MapHero::give_war_machine(WarMachine war_machine) const {
	if (!hero->has_war_machine(war_machine)) hero->give_war_machine(war_machine);
}

void MapHero::teach_random_spell(SpellSchool school, int min_circle, int max_circle, bool any_mastery) const {
	if (min_circle < 1) min_circle = 1;
	if (max_circle > 5) max_circle = 5;
	std::vector<int> spells;
	for (int list = 0; list < 4; list++) {
		if (school != ANY_SCHOOL && school != list + 1) continue;
		for (int i = circle_start[min_circle - 1]; i < circle_start[max_circle]; i++) {
			if (!knows_spell(school_spells[list][i])) spells.push_back(school_spells[list][i]);
		}
	}
	if (!spells.empty()) hero->learn_spell(spells[random((int)spells.size())], any_mastery);
}

void MapHero::add_move_points(int amount) const {
	int points = hero->move_points() + amount;   // may go above the day's maximum
	hero->set_move_points(points < 0 ? 0 : points);
	// the game has no movement icon: the sign takes the boot of the speed bonus
	int signs[BONUS_SPEED + 1] = {};
	signs[BONUS_SPEED] = amount;
	bonus_signs((int*)world, world->hero_object((int*)hero), signs);
}

int MapHero::army_size() const {
	int size = 0;
	ICreature** end;
	for (ICreature** slot = ((IArmy*)hero->army())->slots(&end); slot != end; ++slot) {
		if (engine_object_alive((int*)*slot)) size += (*slot)->count;
	}
	return size;
}

void MapHero::give_random_artifact(ArtifactClass artifact_class) const {
	std::vector<int> artifacts;
	for (int id = 1; id < artifact_table_size; id++) {
		const char* info = artifact_info(id);
		// The Ocean Charm only makes sense on maps with water
		if (*(const int*)(info + 0x24) == artifact_class && info[0x3C] && id != ARTIFACT_OCEAN_CHARM)
			artifacts.push_back(id);
	}
	if (!artifacts.empty()) give_artifact(artifacts[random((int)artifacts.size())]);
}

void MapHero::give_artifact(int artifact, bool bound) const {
	int* world_ref = (int*)world;
	int* hero_ref = (int*)hero;
	int command[0x1C / 4] = {};
	artifact_command(command, &world_ref, &hero_ref, &artifact, &bound);
	run_command(command);
}

void MapHero::remove_artifact(int artifact) const {
	int* object = hero->find_artifact(artifact);
	if (!object) return;
	int* holder = nullptr;
	hold_object(&holder, object);
	hero->remove_artifact((int*)world, object);
	release_object(&holder);
}

int MapHero::artifact_count(int artifact) const {
	return count_equipped_artifact(hero->inventory(), artifact) + count_backpack_artifact(hero->backpack(), artifact);
}

void MapHero::add_luck(int amount) const {
	hero->add_luck(amount);
	int signs[BONUS_SPEED + 1] = {};
	signs[BONUS_LUCK] = amount;
	bonus_signs((int*)world, world->hero_object((int*)hero), signs);
}

void MapHero::add_resource(Resource resource, int amount) const {
	IPlayer* owner = player();
	if (!owner || amount == 0) return;
	int amounts[7];
	memcpy(amounts, owner->resources(), sizeof(amounts));
	amounts[resource] += amount;
	owner->set_resources(amounts);
}

PrimaryStat MapHero::lowest_stat() const {
	const PrimaryStat choices[] = { PRIMARY_ATTACK, PRIMARY_DEFENSE, PRIMARY_SPELLPOWER, PRIMARY_KNOWLEDGE };
	const int values[] = { hero->attack(), hero->defense(), hero->spellpower(), hero->knowledge() };
	int lowest = 0;
	for (int i = 1; i < 4; i++) {
		if (values[i] < values[lowest]) lowest = i;
	}
	return choices[lowest];
}

int MapHero::pending_levels() const {
	int experience = hero->experience();
	int levels = 0;
	while (hero->level() + levels < max_hero_level && level_experience(hero->level() + levels + 1) <= experience) levels++;
	return levels;
}

int MapHero::experience_for_another_level() const {
	int next = hero->level() + pending_levels() + 1;
	return next > max_hero_level ? 0 : level_experience(next) - hero->experience();
}

void MapHero::send_caravan(const std::vector<CreatureGroup>& creatures) const {
	IPlayer* owner = player();
	int* on_map = world->hero_object((int*)hero);
	if (creatures.empty() || !owner || !engine_object_alive(on_map)) return;
	unsigned source = position_of(on_map);
	unsigned destination = source;
	ITown** towns_end;
	for (ITown** town = owner->towns(&towns_end); town != towns_end; ++town) {
		if (!engine_object_alive((int*)*town)) continue;
		destination = (*town)->entrance();
		break;
	}

	int number = saved("caravans") + 1;
	save("caravans", number);
	const char** script_name = hero->script_name();
	EngineString name("h5x-caravan-" + std::string(script_name[0], script_name[1]) + "-" + std::to_string(number));
	int* world_ref = (int*)world;
	int player_id = owner->id();
	int zero = 0;
	int command[0x2C / 4] = {};
	caravan_command(command, &world_ref, &player_id, name.range, &destination, &source, &zero);
	bool created = run_command(command);
	engine_free((char*)command[0x14 / 4]);   // the empty name the cleared command keeps
	if (!created) {
		writeLog(WARNING, "Adventure: the caravan could not be created");
		return;
	}

	Objects_vtable** objects = (Objects_vtable**)world->instance->get_objects((int*)world);
	IMapObject* caravan = (IMapObject*)(*objects)->find((int*)objects, name.range);
	if (!engine_object_alive((int*)caravan)) return;
	int* army = object_army((int*)caravan);
	if (!army) {
		writeLog(WARNING, "Adventure: the caravan has no army");
		return;
	}
	for (const CreatureGroup& group : creatures) {
		add_new_stack(world, group.creature, group.amount, [army](int* stack) { army_add(army, stack, -1); });
	}
}

static int town_building_level(ITown* town, int building) {
	char* name[3] = { nullptr, nullptr, nullptr };
	town->instance->get_building_name((int*)town, name, building);
	int level = 0;
	if (name[0] != name[1]) {
		int* found[2] = { nullptr, nullptr };
		find_building(town->instance->get_buildings((int*)town), found, name);
		if (found[0]) level = *(int*)((char*)found[0] + 0x14);
	}
	engine_free(name[0]);
	return level;
}

void MapHero::add_town_recruits(int creature, int amount) const {
	IPlayer* owner = player();
	if (!owner || amount <= 0) return;
	int dwelling = 6 + creature_tier(creature);      // the town building of the tier's dwelling
	ITown** towns_end;
	for (ITown** town = owner->towns(&towns_end); town != towns_end; ++town) {
		if (!engine_object_alive((int*)*town)) continue;
		IDwelling* recruits = (IDwelling*)*town;
		int current = recruits->creatures(creature);
		// -1: the town doesn't recruit this creature
		if (current < 0 || town_building_level(*town, dwelling) == 0) continue;
		recruits->set_creatures(creature, current + amount);
	}
}
