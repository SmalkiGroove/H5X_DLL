#pragma once
#ifndef HERO_H
#define HERO_H

// AdvMap hero interface (vtable 0x00E7E484, NWorld::CHero subobject +0x1C).
// RE rule: .cursor/rules/h5x-re-hero-stats.mdc (auto-synced).
#include "structs/CombatUnit.h"
#include "types/Functions.h"

typedef void(__thiscall* SetHeroValue)(int*, int);
typedef void(__thiscall* AddExperience)(int*, int, int*);

enum {
	Hero_vtable_addr = 0x00E7E484
};

typedef char(__thiscall* AddArmyStack)(int*, int*, int);
typedef void(__thiscall* GiveBattleBonus)(int*, int*, int, int);
typedef int(__thiscall* GetMoveLimit)(int*, int);
typedef void(__thiscall* RemoveHeroArtifact)(int*, int*, int*);

struct Hero_vtable {
	GetPtr get_player; // 0x00 (0) - 0x00B5ACA0, returns [this+0x128]: the owning IPlayer (AdvMap.h), nullptr without one
	GetInt get_mana; // 0x04 (4) - current mana [this+0x13C]
	GetInt get_luck_raw; // 0x08 (8) - 0x00B4CA10, unclamped, base + has_skill(SKILL_LUCK) bonus
	GetInt get_morale_raw; // 0x0C (12) - 0x00B4CAE0, unclamped, base + has_skill(SKILL_LEADERSHIP) bonus
	GetInt get_attack; // 0x10 (16) - 0x00B4CC50, total, clamped >= 0
	GetInt get_defense; // 0x14 (20) - 0x00B4CCC0, total
	GetInt get_spellpower; // 0x18 (24) - 0x00B4CCF0, total
	GetInt get_knowledge; // 0x1C (28) - 0x00B4CD80, total, clamped >= 1
	GetInt get_level; // 0x20 (32) - 0x00B4C0D0, returns [this+0x64]
	int* call_36;
	int* call_40;
	int* call_44;
	int* call_48;
	int* call_52;
	GetPtr get_script_name; // 0x38 (56) - 0x00B4B340, returns &[this+0x24]: engine string {begin, end, capacity end}
	int* call_60;
	int* call_64;
	int* call_68;
	GetPtr get_army; // 0x48 (72) - 0x00B5A9A0, returns the hero's army (IArmy, Creature.h)
	int* call_76;
	int* call_80;
	int* call_84;
	int* call_88;
	int* call_92;
	int* call_96;
	int* call_100;
	HasValue give_war_machine; // 0x68 (104) - arg = war machine ID (1 ballista, 2 catapult, 3 first aid tent, 4 ammo cart)
	int* call_108;
	HasValue has_war_machine; // 0x70 (112) - arg = war machine ID, char
	GetPtr get_inventory; // 0x74 (116)
	GetPtr get_backpack; // 0x78 (120)
	CheckValue find_artifact; // 0x7C (124) - 0x00B4B6F0, arg = artifact ID: an artifact object of that ID the hero carries, 0 without one
	int* call_128;
	int* call_132;
	int* call_136;
	int* call_140;
	RemoveHeroArtifact remove_artifact; // 0x90 (144) - 0x00B543D0, thiscall(IWorld, artifact object)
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
	HasValue knows_spell; // 0xD0 (208) - 0x00B4C640, arg = spell ID, char: in the known spell vector [this+0x1C4..0x1C8]
	int* call_212;
	int* call_216;
	int* call_220;
	int* call_224;
	int* call_228;
	int* learn_spell; // 0xE8 (232) - 0x00B54720, thiscall(spell ID, flag), returns bool (al, newly learned): func_HeroLearnSpell(CHero = this - 0x1C, spell, no source, flag), the permanent learn path (Mage Guild); flag != 0 also lists the spell in [this+0x2F4], shown in the spellbook without the school mastery (the check is slot 0x158), as for perk spells
	int* add_sourced_spell; // 0xEC (236) - 0x00B54740, thiscall(spell ID, source perk): func_HeroLearnSpell(CHero, spell, perk, 0) (mass / empowered versions granted by a perk)
	int* call_240;
	GetInt get_move_points; // 0xF4 (244) - movement points left
	GetMoveLimit get_max_move_points; // 0xF8 (248) - thiscall(get_move_limit_arg()), the day's movement points
	int* call_252;
	SetHeroValue set_move_points; // 0x100 (256) - set by the command of ChangeHeroStat(STAT_MOVE_POINTS)
	GetInt get_move_limit_arg; // 0x104 (260) - argument of get_max_move_points
	GetInt get_movement_type; // 0x108 (264) - 0x00B4BCD0: 2 with the Angel Wings (flight), 4 with artifact 54, else 0
	int* call_268;
	int* call_272;
	int* call_276;
	int* call_280;
	int* call_284;
	int* call_288;
	int* call_292;
	SetHeroValue set_mana; // 0x128 (296) - 0x00B5AA60, sets the current mana [this+0x13C] (may exceed the maximum)
	GetInt get_mana_points; // 0x12C (300) - 0x00AF8160, returns [this+0x140]: the maximum mana, as cached (new day, knowledge gained)
	CheckValue get_max_mana; // 0x130 (304) - 0x00B4C8F0, arg = knowledge, applies Intelligence bonus
	int* call_308;
	int* call_312;
	GetInt get_luck; // 0x13C (316) - 0x00B4CB40, get_luck_raw clamped to [-5, +5]
	GetInt get_morale; // 0x140 (320) - 0x00B4CB60, get_morale_raw clamped to [-5, +5]
	SetHeroValue add_luck; // 0x144 (324) - 0x00B52CB0, adds to the hero's permanent luck
	int* call_328;
	int* call_332;
	int* call_336;
	int* call_340;
	int* call_344;
	int* call_348;
	int* call_352;
	GetSpellpowerForSpell get_spellpower_for_spell; // 0x164 (356) - 0x00B4B3E0, arg = spellRef, returns 8 for spellpower-independent spells
	int* call_360;
	int* call_364;
	int* call_368;
	CheckValue get_skill_mastery; // 0x174 (372) - 0x00B4D150, also used as has_skill
	int* call_376;
	int* call_380;
	int* call_384;
	int* call_388;
	int* call_392;
	int* is_perk_learnable; // 0x18C (396)
	CheckValue has_hero_spec; // 0x190 (400) - 0x00B4B5A0, compares arg to [this+0x8C]
	GetInt get_hero_spec; // 0x194 (404) - 0x00B4B5C0, returns [this+0x8C]
	AddExperience add_experience; // 0x198 (408) - 0x00B50220, thiscall(amount, IWorld): adds experience (up to the level cap) with its flying sign
	CheckValue experience_gain; // 0x19C (412) - 0x00B4BBB0, arg = base amount: the amount with the hero's experience bonuses
	int* call_416;
	GetInt get_experience; // 0x1A4 (420) - [this+0x60]
	GetInt get_next_level_experience; // 0x1A8 (424) - 0x00B4C8E0, the experience total of the next level
	int* call_428;
	int* call_432;
	int* call_436;
	int* has_free_skill_slot;
	int* call_444;
	int* call_448;
	int* is_skill_at_max_mastery;
	int* call_456;
	int* call_460;
	int* call_464;
	int* call_468;
	int* call_472;
	int* call_476;
	int* call_480;
	int* call_484;
	int* call_488;
	int* call_492;
	int* call_496;
	int* call_500;
	int* call_504;
	int* call_508;
	int* call_512;
	int* call_516;
	int* call_520;
	int* call_524;
	int* call_528;
	int* call_532;
	int* call_536;
	int* call_540;
	int* call_544;
	int* call_548;
	int* call_552;
	int* call_556;
	int* call_560;
	int* call_564;
	int* call_568;
	int* call_572;
	int* call_576;
	int* call_580;
	int* call_584;
	int* call_588;
	GetAdvMapShared get_advmap_shared; // 0x250 (592) - 0x00B531E0 thunk → lazy-load SAdvMapHeroShared @ [this+0xD0]
	int* call_596;
	GetInt get_hero_class; // 0x258 (600) - 0x00B4C0F0, returns [this+0x88] (HeroClass, types/HeroClasses.h)
	GetPtr get_favored_enemies; // 0x25C (604) - 0x00B4CE20, returns [this+0x188]: favored enemy set, its vtable +0x0C (creature id) -> bool
	int* call_608;
	int* call_612;
	GetNameWString get_name_wstring; // 0x268 (616) - 0x00B4D4A0, copies wchar range [this+0x6C..0x70] into out-vector
	int* call_620;
	int* call_624;
	int* call_628;
	int* call_632;
	int* call_636;
	int* call_640;
	GetPortraitTexture get_portrait_texture; // 0x284 (644) - 0x00B532F0, lazy-load STexture via SAdvMapHeroShared
	int* call_648;
	int* call_652;
	int* call_656;
	int* call_660;
	int* call_664;
	int* call_668;
	int* call_672;
	int* call_676;
	int* call_680;
	int* call_684;
	int* call_688;
	int* call_692;
	int* call_696;
	int* call_700;
	int* call_704;
	int* call_708;
	int* call_712;
	int* call_716;
	int* call_720;
	int* call_724;
	int* call_728;
	int* call_732;
	int* call_736;
	int* call_740;
	int* call_744;
	int* call_748;
	int* call_752;
	int* call_756;
	int* call_760;
	int* call_764;
	int* call_768;
	int* call_772;
	int* call_776;
	int* call_780;
	int* call_784;
	int* call_788;
	int* call_792;
	int* call_796;
	int* call_800;
	int* call_804;
	CheckValue get_artifact_set_count; // 0x328 (808) - 0x00B5AD70, arg = set ID, equipped pieces of the set (vector at [this+0x264])
	GetPtr get_artifact_sets; // 0x32C (812) - 0x00B5AC20, returns &[this+0x24C]: set piece counter, 0x00B09FD0 thiscall(set ID, equipped only) -> pieces
	int* call_816;
	int* call_820;
	int* call_824;
	int* call_828;
	int* call_832;
	int* call_836;
	int* call_840;
	int* call_844;
	int* call_848;
	int* call_852;
	int* call_856;
	int* call_860;
	int* call_864;
	int* call_868;
	int* call_872;
	int* call_876;
	int* call_880;
	int* call_884;
	AddArmyStack add_stack; // 0x378 (888) - 0x00B540E0, thiscall(army stack, slot or -1) -> bool: the stack joins the army
	int* call_892;
	int* call_896;
	int* call_900;
	int* call_904;
	int* call_908;
	int* call_912;
	GiveBattleBonus give_battle_bonus; // 0x394 (916) - 0x00B52F60, thiscall(world, bonus, value): until the hero's next battle
};

struct IHero {
	Hero_vtable* instance;

	int* inventory() {
		return instance->get_inventory((int*)this);
	}
	int* backpack() {
		return instance->get_backpack((int*)this);
	}
	int attack() {
		return instance->get_attack((int*)this);
	}
	int defense() {
		return instance->get_defense((int*)this);
	}
	int spellpower() {
		return instance->get_spellpower((int*)this);
	}
	int knowledge() {
		return instance->get_knowledge((int*)this);
	}
	// Maximum mana for a knowledge value (Intelligence bonus applied)
	int max_mana(int knowledge) {
		return instance->get_max_mana((int*)this, knowledge);
	}
	int luck() {
		return instance->get_luck((int*)this);
	}
	int morale() {
		return instance->get_morale((int*)this);
	}
	int mana_points() {
		return instance->get_mana_points((int*)this);
	}
	int hero_class() {
		return instance->get_hero_class((int*)this);
	}
	int* favored_enemies() {
		return instance->get_favored_enemies((int*)this);
	}
	int hero_spec() {
		return instance->get_hero_spec((int*)this);
	}
	bool has_spec(int spec) {
		return instance->has_hero_spec((int*)this, spec) != 0;
	}
	int skill_mastery(int skill) {
		return instance->get_skill_mastery((int*)this, skill);
	}
	// Learns a spell permanently, like the Mage Guild (no effect if the hero can't learn its type); returns whether it is new.
	// any_mastery: the spell stays in the spellbook without the school mastery it needs, also if it was already known.
	bool learn_spell(int spell, bool any_mastery = false) {
		typedef char(__thiscall* LearnSpellFn)(int*, int, int);
		return ((LearnSpellFn)instance->learn_spell)((int*)this, spell, any_mastery) != 0;
	}
	int level() {
		return instance->get_level((int*)this);
	}
	int* army() {
		return instance->get_army((int*)this);
	}
	bool has_war_machine(int war_machine) {
		return instance->has_war_machine((int*)this, war_machine) != 0;
	}
	void give_war_machine(int war_machine) {
		instance->give_war_machine((int*)this, war_machine);
	}
	// The stack joins the army (create it with the world's creature factory)
	bool add_stack(int* stack) {
		return instance->add_stack((int*)this, stack, -1) != 0;
	}
	int move_points() {
		return instance->get_move_points((int*)this);
	}
	int max_move_points() {
		return instance->get_max_move_points((int*)this, instance->get_move_limit_arg((int*)this));
	}
	void set_move_points(int value) {
		instance->set_move_points((int*)this, value);
	}
	// A bonus lasting until the hero's next battle is over (BattleBonus, adventure/AdventureActions.h)
	void give_battle_bonus(int* world, int bonus, int value) {
		instance->give_battle_bonus((int*)this, world, bonus, value);
	}
	// The hero's own random generator (the engine draws its grants from it), IRandomGenerator (Combat.h)
	int* random_generator() {
		return *(int**)((char*)this + 0x184);
	}
	// Owning player (IPlayer, AdvMap.h), nullptr without one
	int* player() {
		return instance->get_player((int*)this);
	}
	int current_mana() {
		return instance->get_mana((int*)this);
	}
	// The maximum mana the game keeps for the hero
	int* max_mana_cache() {
		return (int*)this + 0x140 / 4;
	}
	void set_current_mana(int value) {
		instance->set_mana((int*)this, value);
	}
	int experience() {
		return instance->get_experience((int*)this);
	}
	// Experience as is, up to the level cap, with the flying sign and the level ups
	void add_experience(int amount, int* world) {
		instance->add_experience((int*)this, amount, world);
	}
	// An artifact object of that ID the hero wears or carries, nullptr without one
	int* find_artifact(int artifact_id) {
		return (int*)instance->find_artifact((int*)this, artifact_id);
	}
	void remove_artifact(int* world, int* artifact) {
		instance->remove_artifact((int*)this, world, artifact);
	}
	// Adds to the hero's permanent luck
	void add_luck(int amount) {
		instance->add_luck((int*)this, amount);
	}
	// Gains experience like the game's own grants: the hero's bonuses apply, with the flying sign and the level ups
	void gain_experience(int amount, int* world) {
		instance->add_experience((int*)this, instance->experience_gain((int*)this, amount), world);
	}
	// Script name as an engine string {begin, end, capacity end}
	const char** script_name() {
		return (const char**)instance->get_script_name((int*)this);
	}
	bool knows_spell(int spell) {
		return instance->knows_spell((int*)this, spell) != 0;
	}
	int* artifact_sets() {
		return instance->get_artifact_sets((int*)this);
	}
	int artifact_set_count(int set_id) {
		return instance->get_artifact_set_count((int*)this, set_id);
	}
	bool has_artifact(int artifact_id) {
		int* equipped = inventory();
		return equipped && count_equipped_artifact(equipped, artifact_id) != 0;
	}
	int* name_wstring(int* out) {
		return instance->get_name_wstring((int*)this, out);
	}
	int portrait_texture() {
		return instance->get_portrait_texture((int*)this);
	}
};

// CombatHero (vtable 0x00E8499C) — extends shared CombatUnit interface.
// Subobject: mov edx,[edi+4] / mov eax,[edx+8] / lea ecx,[eax+edi+4]
// (edi = NWorld::ICombatHero interface, complete +0xA0, as returned by a side's vtable +0x0C; its vtable slot 0
//  0x00819270 returns [this+0x10] = the same IHero as hero(). C++: combat_creature_detail::combat_hero_from_outer.)
// AdvMap hero (IHero) at [this - 0x6C].

struct ICombatHero : ICombatUnit {
	IHero* hero() {
		return *(IHero**)((int*)this - 0x6C / 4);
	}
	int mana() {
		return instance->get_mana((int*)this);
	}
	int hero_level() {
		return instance->get_hero_level((int*)this);
	}
	// Effective spellpower with no spell context (skills + artifacts + combat buffs)
	int spellpower() {
		int spellRef[5] = { 0, 0, 0, 0, 0 };
		return instance->get_spellpower((int*)this, spellRef, 0);
	}
	int spellpower(int* spellRef) {
		return instance->get_spellpower((int*)this, spellRef, 0);
	}
	int spell_mastery(int* spellRef) {
		return instance->get_spell_mastery((int*)this, spellRef, 0);
	}
	int has_skill(int skill) {
		return instance->has_skill((int*)this, skill);
	}
	// has_skill as a bool: the game only sets AL (EAX upper bits hold the mastery)
	bool has_perk(int perk) {
		return (char)instance->has_skill((int*)this, perk) != 0;
	}
	bool has_spec(int spec) {
		return instance->has_hero_spec((int*)this, spec) != 0;
	}
	bool has_artifact(int artifact_id) {
		IHero* advHero = hero();
		return advHero && advHero->instance && advHero->has_artifact(artifact_id);
	}
};

// NWorld::ICombatHero interface (NWorld::CCombatHero subobject +0xA0, vtable 0x00E84CC4), the hero counterpart of
// ICombatStack (Creature.h): returned by CombatUnit vtable +0x74 get_combat_hero and by ICombatArmy vtable +0x0C get_combat_hero.
enum {
	CombatHeroInterface_vtable_addr = 0x00E84CC4
};

struct CombatHeroInterface_vtable {
	GetPtr get_hero; // 0x00 (0) - 0x00819270, returns [this+0x10]: IHero
};

struct ICombatHeroInterface {
	CombatHeroInterface_vtable* instance;

	IHero* hero() {
		return (IHero*)instance->get_hero((int*)this);
	}
};

// Favored enemy set of a hero (Hero_vtable get_favored_enemies). Concrete vtable not identified.
struct FavoredEnemies_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	HasValue contains; // 0x0C (12) - thiscall(creature ID) -> char
};

struct IFavoredEnemies {
	FavoredEnemies_vtable* instance;

	bool contains(int creature) {
		return instance->contains((int*)this, creature) != 0;
	}
};

// Hero side of the neutral creature join check (0x008E1AD0, edx; caller 0x004EE640). Concrete vtable not identified.
struct HeroHolder_vtable {
	int* call_0;
	int* call_4;
	int* call_8;
	int* call_12;
	int* call_16;
	GetPtr get_hero; // 0x14 (20) - IHero
};

struct IHeroHolder {
	HeroHolder_vtable* instance;

	IHero* hero() {
		return (IHero*)instance->get_hero((int*)this);
	}
};

#endif