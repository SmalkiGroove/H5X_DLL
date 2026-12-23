#include "pch.h"
#include "events/Stats.h"

// Morale: the hero's own (stats::hero_morale) and what a creature loses to the enemy hero (stats::creature_morale).

namespace stats {
	StatEvent<HeroStat> hero_morale;
	StatEvent<EnemyStat> creature_morale;
}

void HeroMoraleFork();
void CreatureMoraleFork();

int HeroMorale_fork = 0x00B4CAFB;      // IHero get_morale_raw (0x00B4CAE0), before the Pariah check: mov edx,[esi] / push 53h / mov ecx,esi
int HeroMorale_return = 0x00B4CB01;
int CreatureMorale_fork = 0x0098A175;  // func_ComputeMoraleModifiers, enemy hero debuffs, last vanilla one: neg eax / lea esi,[esi+eax*2]
int CreatureMorale_return = 0x0098A17A;

void MoraleHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, HeroMorale_fork, 6, HeroMoraleFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, CreatureMorale_fork, 5, CreatureMoraleFork, 0, 0, 0 });
}

static int __fastcall changed_hero_morale(IHero* hero, int morale) {
	HeroStat stat = { hero, morale };
	stats::hero_morale.apply(stat);
	return stat.value;
}

// enemy_hero_interface = NWorld::ICombatHero of the enemy side (not null)
static int __fastcall changed_creature_morale(int* enemy_hero_interface, int morale) {
	IHero* enemy = combat_creature_detail::combat_hero_from_outer(enemy_hero_interface)->hero();
	if (!enemy) return morale;
	EnemyStat stat = { enemy, morale };
	stats::creature_morale.apply(stat);
	return stat.value;
}

// esi = IHero, edi = morale being summed
__declspec(naked) void HeroMoraleFork() {
	__asm
	{
		mov ecx, esi
		mov edx, edi
		call changed_hero_morale
		mov edi, eax

		mov edx, dword ptr [esi]
		push 0x53
		mov ecx, esi
		jmp [HeroMorale_return]
	}
}

// edi = enemy hero (NWorld::ICombatHero interface), esi = morale being summed, eax = vanilla count to replay
__declspec(naked) void CreatureMoraleFork() {
	__asm
	{
		neg eax
		lea esi, dword ptr [esi + eax * 2]

		mov ecx, edi
		mov edx, esi
		call changed_creature_morale
		mov esi, eax
		jmp [CreatureMorale_return]
	}
}
