#include "pch.h"
#include "events/Stats.h"

// The primary stats of a hero (stats::primary_*). The game only reaches its four totals through the hero's vtable
// (0x00E7E484 +0x10 attack, +0x14 defense, +0x18 spellpower, +0x1C knowledge): the slots point to functions adding the
// effects to the game's value. The same for the flight type of a hero (+0x108, stats::movement_type).

namespace stats {
	StatEvent<HeroStat> primary_attack;
	StatEvent<HeroStat> primary_defense;
	StatEvent<HeroStat> primary_spellpower;
	StatEvent<HeroStat> primary_knowledge;
	StatEvent<HeroStat> movement_type;
}

typedef int(__thiscall* PrimaryStatFn)(IHero*);

static int with_effects(IHero* hero, PrimaryStatFn game_value, const StatEvent<HeroStat>& event) {
	HeroStat stat = { hero, game_value(hero) };
	event.apply(stat);
	return stat.value;
}

static int __fastcall attack(IHero* hero) {
	return with_effects(hero, (PrimaryStatFn)0x00B4CC50, stats::primary_attack);
}
static int __fastcall defense(IHero* hero) {
	return with_effects(hero, (PrimaryStatFn)0x00B4CCC0, stats::primary_defense);
}
static int __fastcall spellpower(IHero* hero) {
	return with_effects(hero, (PrimaryStatFn)0x00B4CCF0, stats::primary_spellpower);
}
static int __fastcall knowledge(IHero* hero) {
	return with_effects(hero, (PrimaryStatFn)0x00B4CD80, stats::primary_knowledge);
}

static int __fastcall movement_type(IHero* hero) {
	return with_effects(hero, (PrimaryStatFn)0x00B4BCD0, stats::movement_type);
}

void PrimaryStatHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_INT, Hero_vtable_addr + 0x10, 4, nullptr, (int)attack, 0, 0 });
	assembly_patches.push_back({ PATCH_INT, Hero_vtable_addr + 0x14, 4, nullptr, (int)defense, 0, 0 });
	assembly_patches.push_back({ PATCH_INT, Hero_vtable_addr + 0x18, 4, nullptr, (int)spellpower, 0, 0 });
	assembly_patches.push_back({ PATCH_INT, Hero_vtable_addr + 0x1C, 4, nullptr, (int)knowledge, 0, 0 });
	assembly_patches.push_back({ PATCH_INT, Hero_vtable_addr + 0x108, 4, nullptr, (int)movement_type, 0, 0 });
}
