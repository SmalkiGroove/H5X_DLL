#include "pch.h"
#include "events/Stats.h"

// Initiative: what the hero adds to its creatures (stats::creature_initiative / creature_initiative_percent), what it
// takes from the enemy creatures (stats::enemy_creature_initiative) and the hero's own (stats::hero_initiative).

namespace stats {
	StatEvent<HeroRate> creature_initiative;
	StatEvent<HeroStat> creature_initiative_percent;
	StatEvent<EnemyRate> enemy_creature_initiative;
	StatEvent<HeroInitiative> hero_initiative;
}

void CreatureInitiativeFork();
void EnemyInitiativeFork();
void HeroInitiativeFork();

int CreatureInitiative_fork = 0x004BC2BF;  // inventory fetch and the vanilla Celestial Justicar Sword check (+20%), both replaced
int CreatureInitiative_return = 0x004BC2D8;
int EnemyInitiative_fork = 0x008A4621;     // the vanilla Staff of the Netherworld multiplier, replaced
int EnemyInitiative_return = 0x008A464B;
int HeroInitiative_fork = 0x00BC1F77;      // end of the hero initiative getter (vtable +0x1BC, impl 0x00BC1EB0): mov ecx,[esp+0Ch] / test ecx,ecx
int HeroInitiative_return = 0x00BC1F7D;

void InitiativeHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, CreatureInitiative_fork, 25, CreatureInitiativeFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, EnemyInitiative_fork, 42, EnemyInitiativeFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, HeroInitiative_fork, 6, HeroInitiativeFork, 0, 0, 0 });
}

static float __fastcall initiative_flat(IHero* hero) {
	HeroRate stat = { hero, 0.0f };
	stats::creature_initiative.apply(stat);
	return stat.value;
}

static int __fastcall initiative_percent(IHero* hero) {
	HeroStat stat = { hero, 0 };
	stats::creature_initiative_percent.apply(stat);
	return stat.value;
}

static float __fastcall enemy_initiative_multiplier(IHero* enemy) {
	EnemyRate stat = { enemy, 1.0f };
	stats::enemy_creature_initiative.apply(stat);
	return stat.value;
}

// combat_hero = the hero's CombatUnit subobject (+0x11C). Added after the hero specialty multiplier (spec 0x29 does not
// scale it).
static float __fastcall hero_initiative_bonus(ICombatHero* combat_hero) {
	HeroInitiative stat = { combat_hero, combat_hero->hero(), 0.1f };
	if (!stat.hero || !stat.hero->inventory()) return stat.value;
	stats::hero_initiative.apply(stat);
	// every hero: +0.08 per knowledge point (AdvMap hero vtable +0x1C)
	stat.value += 0.08f * stat.hero->knowledge();
	return stat.value;
}

// edx = hero vtable, ecx = hero (IHero). At return the game expects edi = inventory, esi = percentage, flat initiative
// float at [esp+0x20].
__declspec(naked) void CreatureInitiativeFork() {
	__asm
	{
		push ecx                            // hero
		call dword ptr [edx]Hero_vtable.get_inventory
		mov edi, eax

		pop ecx
		push ecx
		call initiative_flat                // st0
		pop ecx
		fadd dword ptr [esp + 0x20]
		fstp dword ptr [esp + 0x20]

		call initiative_percent
		mov esi, eax

		jmp [CreatureInitiative_return]
	}
}

// eax = enemy hero (IHero), initiative float at [esp+0x10]
__declspec(naked) void EnemyInitiativeFork() {
	__asm
	{
		mov ecx, eax
		call enemy_initiative_multiplier    // st0
		fmul dword ptr [esp + 0x10]
		fstp dword ptr [esp + 0x10]
		jmp [EnemyInitiative_return]
	}
}

// esi = combat hero on both paths, hero initiative float at [esp+4]
__declspec(naked) void HeroInitiativeFork() {
	__asm
	{
		mov ecx, esi
		call hero_initiative_bonus          // st0
		fadd dword ptr [esp + 0x4]
		fstp dword ptr [esp + 0x4]

		mov ecx, dword ptr [esp + 0xC]      // replicate overwritten game code
		test ecx, ecx
		jmp [HeroInitiative_return]
	}
}
