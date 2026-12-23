#include "pch.h"
#include "events/Stats.h"

// Speed the hero adds to its creatures (stats::creature_speed).

namespace stats {
	StatEvent<HeroStat> creature_speed;
}

void SpeedFork();

// creature speed: the 40 bytes replaced held the vanilla artifact bonus (Boots of Swiftness +1, Ring of Caution -1, both
// gone in H5X) up to sub ebx,eax
int Speed_fork = 0x004BC139;
int Speed_return = 0x004BC161;  // call [edx+330h], then ebx is added to the speed

void SpeedHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, Speed_fork, 40, SpeedFork, 0, 0, 0 });
}

static int __fastcall speed_bonus(IHero* hero) {
	HeroStat stat = { hero, 0 };
	stats::creature_speed.apply(stat);
	return stat.value;
}

// esi = IHero, edi = speed accumulator (kept). At return the game expects ebx = the bonus, edx = [esi] and ecx = esi for
// its call [edx+330h].
__declspec(naked) void SpeedFork() {
	__asm
	{
		mov ecx, esi
		call speed_bonus
		mov ebx, eax
		mov edx, dword ptr [esi]
		mov ecx, esi
		jmp [Speed_return]
	}
}
