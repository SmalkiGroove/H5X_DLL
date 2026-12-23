#include "pch.h"
#include "events/Stats.h"

// Luck: the hero's own (stats::hero_luck), what a creature loses to the enemy hero (stats::creature_luck) and whether a
// creature may roll it at all (stats::luck_roll).

namespace stats {
	StatEvent<HeroStat> hero_luck;
	StatEvent<EnemyStat> creature_luck;
	StatEvent<LuckRoll> luck_roll;
}

void HeroLuckFork();
void CreatureLuckFork();
void LuckRollFork();

int HeroLuck_fork = 0x00B4CA2B;        // IHero get_luck_raw (0x00B4CA10), after the luck skill: mov edi,[esi+228h]
int HeroLuck_return = 0x00B4CA31;
// func_ComputeLuckModifiers, enemy hero debuffs, from the vanilla Cursed Ring on: neg eax / lea esi,[esi+eax*2]. The 34
// bytes replaced held the vanilla Cursed Ring (-2 each) and Dead Man's Curse (-1): both are effect files now.
int CreatureLuck_fork = 0x00989E4E;
int CreatureLuck_return = 0x00989E70;
int LuckRoll_fork = 0x008A3F0F;        // creature luck roll (CombatUnit +0x1D0, 0x008A3EF0): mov edi,[esi-94h]
int LuckRoll_return = 0x008A3F15;
int LuckRoll_end = 0x008A3F3B;         // fld 1.0 (no luck); pop edi; pop esi; pop ecx; ret

void LuckHooks_init(pugi::xml_document& doc) {
	// the luck of the hero's base luck comes from the Avenger mastery, not from the Luck skill: push 5 -> Avenger
	assembly_patches.push_back({ PATCH_BYTE, 0x00B4CA1E, 1, nullptr, SKILL_AVENGER, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, HeroLuck_fork, 6, HeroLuckFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, CreatureLuck_fork, 34, CreatureLuckFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, LuckRoll_fork, 6, LuckRollFork, 0, 0, 0 });
}

static int __fastcall changed_hero_luck(IHero* hero, int luck) {
	HeroStat stat = { hero, luck };
	stats::hero_luck.apply(stat);
	return stat.value;
}

// enemy_hero_interface = NWorld::ICombatHero of the enemy side (not null)
static int __fastcall changed_creature_luck(int* enemy_hero_interface, int luck) {
	IHero* enemy = combat_creature_detail::combat_hero_from_outer(enemy_hero_interface)->hero();
	if (!enemy) return luck;
	EnemyStat stat = { enemy, luck };
	stats::creature_luck.apply(stat);
	return stat.value;
}

static int __fastcall luck_roll_allowed(ICombatUnit* unit) {
	ICombatHero* owner = ((ICombatCreature*)unit)->owner();
	IHero* hero = owner ? owner->hero() : nullptr;
	if (!hero) return 1;
	LuckRoll roll = { hero, true };
	stats::luck_roll.apply(roll);
	return roll.allowed;
}

// esi = IHero, ebx = luck being summed
__declspec(naked) void HeroLuckFork() {
	__asm
	{
		mov ecx, esi
		mov edx, ebx
		call changed_hero_luck
		mov ebx, eax

		mov edi, dword ptr [esi + 0x228]
		jmp [HeroLuck_return]
	}
}

// edi = enemy hero (NWorld::ICombatHero interface), esi = luck being summed
__declspec(naked) void CreatureLuckFork() {
	__asm
	{
		mov ecx, edi
		mov edx, esi
		call changed_creature_luck
		mov esi, eax
		jmp [CreatureLuck_return]
	}
}

// esi = creature CombatUnit subobject, eax = game value still needed after the return
__declspec(naked) void LuckRollFork() {
	__asm
	{
		push eax
		mov ecx, esi
		call luck_roll_allowed
		test eax, eax
		pop eax
		je LUCK_FORBIDDEN

		mov edi, dword ptr [esi - 0x94]
		jmp [LuckRoll_return]

	LUCK_FORBIDDEN:
		jmp [LuckRoll_end]
	}
}
