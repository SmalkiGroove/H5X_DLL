#pragma once
#ifndef ADVMAP_H
#define ADVMAP_H

// Adventure map world objects reached from Lua handlers: script owner, world, players, towns / dwellings.
// RE rule: .cursor/rules/h5x-re-lua-engine.mdc.
#include "types/types.h"
#include "types/Functions.h"

typedef void(__thiscall* PostCommand)(int*, int*);
typedef int*(__thiscall* FindObject)(int*, char**);
typedef int*(__thiscall* GetPlayer)(int*, int);
typedef void(__thiscall* SetDwellingCreatures)(int*, int, int);
typedef int*(__thiscall* GetResources)(int*);
typedef void(__thiscall* SetResources)(int*, const int*);
typedef char(__thiscall* HasVariable)(int*, char**);
typedef const char**(__thiscall* GetVariable)(int*, char**);
typedef void(__thiscall* SetVariable)(int*, char**, char**);
typedef void(__thiscall* EraseVariable)(int*, char**);
typedef int(__thiscall* AddCombatResult)(int*, int*);
typedef int*(__thiscall* GetHeroObject)(int*, int*);
typedef int*(__thiscall* FindByName)(int*, char**);
typedef void(__thiscall* GetBuildingName)(int*, char**, int);
typedef int*(__thiscall* GetBuildings)(int*);
typedef char(__thiscall* ExecuteCommand)(int*);
typedef void(__thiscall* ClearCommand)(int*);

// NWorld::IPlayer (NWorld::CPlayer subobject +0x1C, vtable 0x00E1A09C), from World_vtable get_player.
enum {
	Player_vtable_addr = 0x00E1A09C
};

struct Player_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	int* call_28;
	int* call_32;
	int* call_36;
	int* call_40;
	GetInt get_id; // 0x2C (44) - 0x00720E90, returns [this+0x78], player ID 1..8
	int* call_48;
	int* call_52;
	int* call_56;
	int* call_60;
	int* call_64;
	int* call_68;
	int* call_72;
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	int* call_92;
	int* call_96;
	int* call_100;
	int* call_104;
	GetInt is_active; // 0x6C (108) - 0x00C61A70, returns [this+0x7C], 0 when the player doesn't take part in the game
	int* call_112;
	int* call_116;
	int* call_120;
	int* call_124;
	int* call_128;
	int* call_132;
	int* call_136;
	int* call_140;
	int* call_144;
	int* call_148;
	int* call_152;
	int* call_156;
	int* call_160;
	int* call_164;
	int* call_168;
	int* call_172;
	int* call_176;
	int* call_180;
	int* call_184;
	int* call_188;
	GetPtr get_heroes; // 0xC0 (192) - 0x004FB7A0, returns &[this+0x18]: vector {begin, end} of IHero*, the heroes on the map (not the town garrisons)
	GetPtr get_towns; // 0xC4 (196) - 0x004FB7C0, returns &[this+0x98]: vector {begin, end} of ITown*
	int* call_200;
	int* call_204;
	int* call_208;
	int* call_212;
	GetResources get_resources; // 0xD8 (216) - 0x00BA03D0, thiscall() -> the player's int[7] (wood ... gold), read by CAddPlayerMoneyCmd
	SetResources set_resources; // 0xDC (220) - 0x004FC3E0, thiscall(int[7]), written back by CAddPlayerMoneyCmd
	int* call_224;
	int* call_228;
	GetResources get_pending_income; // 0xE8 (232) - 0x00500D00, thiscall() -> int[7] of the day's income, paid by the day advance
	SetResources set_pending_income; // 0xEC (236) - 0x00500D10, thiscall(int[7])
	int* call_240;
	GetResources get_income_breakdown; // 0xF4 (244) - 0x00500D40, thiscall() -> the day's income by source, read by the resource tooltip
	int* call_248;
	int* call_252;
	int* call_256;
	int* call_260;
	int* call_264;
	int* call_268;
	int* call_272;
	int* call_276;
	int* call_280;
	int* call_284;
	int* call_288;
	int* call_292;
	int* call_296;
	int* call_300;
	int* call_304;
	int* call_308;
	int* call_312;
	int* call_316;
	int* call_320;
	int* call_324;
	int* call_328;
	int* call_332;
	int* call_336;
	int* call_340;
	int* call_344;
	int* call_348;
	int* call_352;
	int* call_356;
	int* call_360;
	int* call_364;
	int* call_368;
	int* call_372;
	int* call_376;
	int* call_380;
	int* call_384;
	GetFlag is_human_player; // 0x184 (388) - 0x00500D60, [this+0x74] == 0
	GetInt get_host_type; // 0x188 (392) - 0x00B7F260, returns [this+0x74], 0 = HUMAN
};

struct IHero;    // Hero.h
struct ITown;

struct IPlayer {
	Player_vtable* instance;

	// The int[7] of the player's resources, wood to gold
	int* resources() {
		return instance->get_resources((int*)this);
	}
	void set_resources(const int* amounts) {
		instance->set_resources((int*)this, amounts);
	}

	// Heroes on the map [begin, end)
	IHero** heroes(IHero*** end) {
		IHero*** vector = (IHero***)instance->get_heroes((int*)this);
		*end = vector[1];
		return vector[0];
	}
	// Towns [begin, end)
	ITown** towns(ITown*** end) {
		ITown*** vector = (ITown***)instance->get_towns((int*)this);
		*end = vector[1];
		return vector[0];
	}
	int id() {
		return instance->get_id((int*)this);
	}
	bool is_active() {
		return instance->is_active((int*)this) != 0;
	}
	bool is_human() {
		return instance->get_host_type((int*)this) == 0;
	}
	// Adds to the income computed for the day: paid with it, and listed under "Abilities" in the resource tooltip
	void add_income(const int* amounts) {
		// int[7] lists of the breakdown: the total of the heroes' sources, and their "Abilities" (0x00451A00 sums them)
		const int hero_total = 0x00 / 4, abilities = 0x38 / 4;
		int* breakdown = instance->get_income_breakdown((int*)this);
		const int* pending = instance->get_pending_income((int*)this);
		int values[7];
		for (int i = 0; i < 7; i++) {
			values[i] = pending[i] + amounts[i];
			breakdown[hero_total + i] += amounts[i];
			breakdown[abilities + i] += amounts[i];
		}
		instance->set_pending_income((int*)this, values);   // also refreshes the screen
	}
};

// The game's artifact set table, from World_vtable get_artifact_set_table. A key is a set's position in the set list of
// DefaultStats; the hero's set piece counter (IHero +0x24C) is keyed by it.
struct ArtifactSetTable_vtable {
	int* call_0;
	CheckValue get_set_id; // 0x04 (4) - arg = key, the set's ARTIFACT_SET_* ID (func_UpdateArtifactSetCounts, 0x00B51642)
};

struct IArtifactSetTable {
	ArtifactSetTable_vtable* instance;

	int set_id(int key) {
		return instance->get_set_id((int*)this, key);
	}
};

// NWorld::CWorld (vtable 0x00E6260C, primary), from AdventureMap_vtable get_world.
enum {
	World_vtable_addr = 0x00E6260C
};

struct World_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	GetPtr get_game_params; // 0x14 (20) - 0x0098C470, returns &[this+0x88]: +0x00 multiplayer flag, +0x01 hotseat flag
	int* call_24;
	int* call_28;
	int* call_32;
	int* call_36;
	GetPlayer get_floor; // 0x28 (40) - 0x0098D230, arg = floor 0 / 1: the floor (MapFloor_vtable), 0 past the last
	int* call_44;
	int* call_48;
	int* call_52;
	GetPtr get_artifact_factory; // 0x38 (56) - 0x00633CC0, creates artifacts (used by CAddArtifactCmd)
	int* call_60;
	int* call_64;
	int* call_68;
	int* call_72;
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	int* call_92;
	int* call_96;
	int* call_100;
	GetPlayer get_player; // 0x68 (104) - 0x0098D2C0, thiscall(player ID 1..8) -> IPlayer, nullptr when absent
	int* call_108;
	int* call_112;
	int* call_116;
	int* call_120;
	int* call_124;
	int* call_128;
	int* call_132;
	int* call_136;
	int* call_140;
	int* call_144;
	GetPtr get_creature_factory; // 0x94 (148) - 0x00819280, returns [this+0x18]: creates army stacks (0x004BD4D0)
	int* call_152;
	int* call_156;
	int* call_160;
	int* call_164;
	GetPtr get_date; // 0xA8 (168) - 0x00C61AB0, returns &[this+0x48]: days passed since the start (0 on day 1)
	int* call_172;
	int* call_176;
	int* call_180;
	int* call_184;
	int* call_188;
	int* call_192;
	int* call_196;
	int* call_200;
	int* call_204;
	int* call_208;
	int* call_212;
	int* call_216;
	int* call_220;
	int* call_224;
	int* call_228;
	int* call_232;
	int* call_236;
	int* call_240;
	int* call_244;
	int* call_248;
	int* call_252;
	GetHeroObject get_hero_object; // 0x100 (256) - thiscall(IHero) -> the hero's object on the map, nullptr when not on it
	int* call_260;
	int* call_264;
	int* call_268;
	int* call_272;
	int* call_276;
	int* call_280;
	int* call_284;
	int* call_288;
	int* call_292;
	int* call_296;
	int* call_300;
	int* call_304;
	int* call_308;
	int* call_312;
	int* call_316;
	GetPtr get_objects; // 0x140 (320) - the map objects by name (Objects_vtable)
	int* call_324;
	int* call_328;
	int* call_332;
	int* call_336;
	int* call_340;
	int* call_344;
	int* call_348;
	int* call_352;
	int* call_356;
	int* call_360;
	int* call_364;
	int* call_368;
	int* call_372;
	int* call_376;
	int* call_380;
	int* call_384;
	int* call_388;
	int* call_392;
	int* call_396;
	int* call_400;
	int* call_404;
	int* call_408;
	int* call_412;
	int* call_416;
	int* call_420;
	int* call_424;
	int* call_428;
	int* call_432;
	int* call_436;
	int* call_440;
	int* call_444;
	int* call_448;
	int* call_452;
	int* call_456;
	int* call_460;
	int* call_464;
	int* call_468;
	int* call_472;
	int* call_476;
	int* call_480;
	int* call_484;
	GetPtr get_artifact_set_table; // 0x1E8 (488) - 0x00CBD3E0, returns [this+0x194] (ArtifactSetTable_vtable)
	int* call_492;
	int* call_496;
	int* call_500;
	AddCombatResult add_combat_result; // 0x1F8 (504) - 0x0099F8D0, records a finished combat (GetSavedCombatArmy*)
	int* call_508;
	int* call_512;
	int* call_516;
	int* call_520;
	int* call_524;
	int* call_528;
	int* call_532;
	GetPtr get_variables; // 0x218 (536) - 0x0099E610, the script variables of the game (SetGameVar), saved with it
};

// Script variables of the game (CWorldVariablesTable), from World_vtable get_variables. Names and values are engine
// strings {begin, end, capacity end}.
struct Variables_vtable {
	HasVariable exists; // 0x00 (0) - thiscall(&name)
	GetVariable get; // 0x04 (4) - thiscall(&name) -> the value
	SetVariable set; // 0x08 (8) - thiscall(&name, &value)
	EraseVariable erase; // 0x0C (12) - thiscall(&name)
};

struct IVariables {
	Variables_vtable* instance;
};

struct IWorld {
	World_vtable* instance;

	char* game_params() {
		return (char*)instance->get_game_params((int*)this);
	}
	IArtifactSetTable* artifact_set_table() {
		return (IArtifactSetTable*)instance->get_artifact_set_table((int*)this);
	}
	IPlayer* player(int id) {
		return (IPlayer*)instance->get_player((int*)this, id);
	}
	int* artifact_factory() {
		return instance->get_artifact_factory((int*)this);
	}
	// A floor of the map (MapFloor_vtable), nullptr past the last one
	int* floor(int index) {
		return instance->get_floor((int*)this, index);
	}
	// The hero's object on the map (an interface with a virtual IAdvMapObject base), nullptr when not on it
	int* hero_object(int* hero) {
		return instance->get_hero_object((int*)this, hero);
	}
	int* creature_factory() {
		return instance->get_creature_factory((int*)this);
	}
	int days_passed() {
		return *instance->get_date((int*)this);
	}
	IVariables* variables() {
		return (IVariables*)instance->get_variables((int*)this);
	}
};

// NWorld::CAdvMapTown town interface (subobject +0xF8, vtable 0x00E95844), from Player_vtable get_towns.
enum {
	Town_vtable_addr = 0x00E95844
};

struct Town_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	CheckValue get_hero; // 0x18 (24) - 0x00CCEFA0, thiscall(bool garrison): [this+0x3C] garrison hero, [this+0x40] visiting hero (IHero, check it with engine_object_alive)
	int* call_28;
	int* call_32;
	int* call_36;
	int* call_40;
	int* call_44;
	GetBuildings get_buildings; // 0x30 (48) - 0x00CD8850, the buildings by name
	int* call_52;
	int* call_56;
	int* call_60;
	int* call_64;
	int* call_68;
	int* call_72;
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	GetBuildingName get_building_name; // 0x5C (92) - 0x00CD18F0, thiscall(out engine string, building ID): empty without one
	int* call_96;
	int* call_100;
	int* call_104;
	int* call_108;
	int* call_112;
	int* call_116;
	int* call_120;
	int* call_124;
	int* call_128;
	int* call_132;
	int* call_136;
	int* call_140;
	int* call_144;
	int* call_148;
	int* call_152;
	int* call_156;
	int* call_160;
	int* call_164;
	int* call_168;
	int* call_172;
	int* call_176;
	int* call_180;
	int* call_184;
	int* call_188;
	int* call_192;
	ThiscallVoid_IntPtr_IntPtr get_entrance; // 0xC4 (196) - 0x00CCF590, thiscall(out packed position): the tile at the gates, where the game's caravans go
};

struct ITown {
	Town_vtable* instance;

	IHero* garrison_hero() {
		return (IHero*)instance->get_hero((int*)this, 1);
	}
	IHero* visiting_hero() {
		return (IHero*)instance->get_hero((int*)this, 0);
	}
	// Packed position of the tile at the gates (the town's own position is inside its walls)
	unsigned entrance() {
		unsigned position = 0;
		instance->get_entrance((int*)this, (int*)&position);
		return position;
	}
};

// Town / dwelling recruits, as used by the Lua handlers SetObjectDwellingCreatures (0x005CD270),
// GetObjectDwellingCreatures (0x005CD530) and NWorld::CSetDwellingCreaturesCmd execute (0x00427C00).
// Concrete vtable not identified (an NWorld::CAdvMapTown / CAdvMapDwelling subobject).
struct Dwelling_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	int* call_28;
	int* call_32;
	int* call_36;
	int* call_40;
	int* call_44;
	int* call_48;
	int* call_52;
	int* call_56;
	int* call_60;
	int* call_64;
	int* call_68;
	int* call_72;
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	int* call_92;
	int* call_96;
	int* call_100;
	int* call_104;
	int* call_108;
	int* call_112;
	int* call_116;
	int* call_120;
	int* call_124;
	int* call_128;
	int* call_132;
	int* call_136;
	int* call_140;
	int* call_144;
	int* call_148;
	int* call_152;
	int* call_156;
	int* call_160;
	int* call_164;
	int* call_168;
	int* call_172;
	int* call_176;
	int* call_180;
	int* call_184;
	int* call_188;
	int* call_192;
	int* call_196;
	int* call_200;
	int* call_204;
	int* call_208;
	int* call_212;
	int* call_216;
	int* call_220;
	int* call_224;
	int* call_228;
	int* call_232;
	int* call_236;
	int* call_240;
	int* call_244;
	int* call_248;
	SetDwellingCreatures set_creatures; // 0xFC (252) - thiscall(creature ID, count): sets the recruits of the creature
	CheckValue get_creatures; // 0x100 (256) - thiscall(creature ID) -> recruits of the creature
};

struct IDwelling {
	Dwelling_vtable* instance;

	int creatures(int creature) {
		return instance->get_creatures((int*)this, creature);
	}
	void set_creatures(int creature, int count) {
		instance->set_creatures((int*)this, creature, count);
	}
};

// Adventure map object, from AdventureMap_vtable find_object. Concrete vtable not identified.
struct MapObject_vtable {
	int* call_0;
	GetPtr get_army_owner; // 0x04 (4) - ArmyOwner_vtable, nullptr without an army
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	int* call_28;
	int* call_32;
	int* call_36;
	int* call_40;
	int* call_44;
	int* call_48;
	int* call_52;
	int* call_56;
	GetPtr get_dwelling; // 0x3C (60) - IDwelling of a town / dwelling (check it with engine_object_alive)
	int* call_64;
	int* call_68;
	int* call_72;
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	int* call_92;
	int* call_96;
	int* call_100;
	int* call_104;
	int* call_108;
	int* call_112;
	int* call_116;
	int* call_120;
	int* call_124;
	int* call_128;
	int* call_132;
	int* call_136;
	int* call_140;
	int* call_144;
	int* call_148;
	int* call_152;
	int* call_156;
	int* call_160;
	GetPtr get_position; // 0xA4 (164) - &packed position: x | y << 10 | floor << 20
};

// From MapObject_vtable get_army_owner
struct ArmyOwner_vtable {
	int* call_0;
	GetInt get_player_id; // 0x04 (4) - owner 1..8, 0 without one
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	int* call_28;
	GetPtr get_army; // 0x20 (32)
};

// Map objects by script name, from World_vtable get_objects
struct Objects_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	int* call_28;
	FindByName find; // 0x20 (32) - thiscall(&name) -> IMapObject
};

// A floor of the map, from World_vtable get_floor
struct MapFloor_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	GetPtr get_objects; // 0x18 (24) - vector {begin, end} of the objects on the floor (MapEntry_vtable), some released
};

// An object of a floor, as the script GetObjectNamesByType reads it (0x005E0660)
struct MapEntry_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	int* call_28;
	int* call_32;
	int* call_36;
	int* call_40;
	int* call_44;
	int* call_48;
	int* call_52;
	int* call_56;
	int* call_60;
	int* call_64;
	int* call_68;
	int* call_72;
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	int* call_92;
	int* call_96;
	int* call_100;
	int* call_104;
	int* call_108;
	int* call_112;
	int* call_116;
	int* call_120;
	int* call_124;
	int* call_128;
	int* call_132;
	int* call_136;
	GetPtr get_shared; // 0x8C (140) - the object's database data (NDb shared object)
	GetPtr get_name; // 0x90 (144) - the object's script name, engine string
};

// World commands run directly by the DLL (they are not posted: effects already run inside the world simulation)
struct Command_vtable {
	ClearCommand clear; // 0x00 (0) - releases the references the command holds
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	int* call_20;
	int* call_24;
	ExecuteCommand execute; // 0x1C (28)
};

// A finished combat as the world records it (0x00996D50): sides[0] is the winner
struct CombatResultStack {
	int creature;
	int count;                  // at the start of the combat
	int died;
};

struct CombatResultSide {
	int player;                 // 1..8, 0 for a neutral army
	const char* hero_name[3];   // engine string: the hero's script name, empty without a hero
	CombatResultStack* stacks[3];

	const CombatResultStack* begin() const { return stacks[0]; }
	const CombatResultStack* end() const { return stacks[1]; }
	bool has_hero() const { return hero_name[0] != hero_name[1]; }
	bool neutral() const { return player == 0 && !has_hero(); }
};

struct CombatResult {
	int kind;
	CombatResultSide* sides[3];
};

struct IMapObject {
	MapObject_vtable* instance;

	IDwelling* dwelling() {
		return (IDwelling*)instance->get_dwelling((int*)this);
	}
};

// NAdventureMapScript::IAdventureMap (RTTI type descriptor 0x00F34FCC): owner of the "advmap" Lua engine.
// Implementations: NUI::CAdventureController (vtable 0x00E29A2C, single player) and NWorld::CWorldScriptSystem
// (vtable 0x00E61D14, multiplayer / hotseat).
enum {
	AdventureController_vtable_addr = 0x00E29A2C,
	WorldScriptSystem_vtable_addr = 0x00E61D14
};

struct AdventureMap_vtable {
	GetPtr get_world; // 0x00 (0) - controller 0x00819280 (returns [this+0x18]); script system 0x00724930 — IWorld
	PostCommand post_command; // 0x04 (4) - controller 0x006035D0 (transceiver at +0x1C); script system 0x0098D050 — thiscall(world command): executed with the next world segment in single player, at once by the world script system
	GetPtr get_variables; // 0x08 (8) - controller 0x0060A650 ([this+0x8C], the interface's own table), script system 0x0098D080 (the world's) — the variables table of the map scripts
	CheckValue random; // 0x0C (12) - controller 0x006035E0; script system 0x0098D090 — thiscall(n) -> [0, n)
	int* call_16;
	int* call_20;
	int* call_24;
	FindObject find_object; // 0x1C (28) - controller 0x00603400 (world vtable +0x140, then +0x20); script system 0x0098D0E0 — thiscall(engine string* name) -> map object
};

struct IAdventureMap {
	AdventureMap_vtable* instance;

	IWorld* world() {
		return (IWorld*)instance->get_world((int*)this);
	}
	IVariables* variables() {
		return (IVariables*)instance->get_variables((int*)this);
	}
	void post_command(int* command) {
		instance->post_command((int*)this, command);
	}
	int random(int range) {
		return instance->random((int*)this, range);
	}
	IMapObject* find_object(const char* name) {
		char* str[3] = { nullptr, nullptr, nullptr };
		make_engine_string(str, 0, name, name + strlen(name));
		IMapObject* object = (IMapObject*)instance->find_object((int*)this, str);
		engine_free(str[0]);
		return object;
	}
};

#endif
