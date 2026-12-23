#include "pch.h"
#include "events/Stats.h"

// Maximum health the hero adds to each of its creatures (stats::creature_health).

namespace stats {
	StatEvent<HealthStat> creature_health;
}

void HealthFork();

int Health_fork = 0x004BC4F4;    // creature HP with hero bonuses, after the Ring of Vitality count: mov ecx,[ebx+1Ch] / lea ebp,[edi+eax*2]
int Health_return = 0x004BC4FA;  // call 0x0089FBF0 (creature data, ecx = creature id)

void HealthHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, Health_fork, 6, HealthFork, 0, 0, 0 });
}

static int __fastcall health_bonus(IHero* hero, ICreature* creature, int bonus) {
	HealthStat stat = { hero, get_creature_data(creature->type_id)[0x64 / 4], bonus };
	stats::creature_health.apply(stat);
	return stat.value;
}

// esi = IHero, ebx = ICreature, edi = HP bonus so far, eax = Ring of Vitality count; result in ebp
__declspec(naked) void HealthFork() {
	__asm
	{
		lea ebp, dword ptr [edi + eax * 2]    // vanilla Ring of Vitality: +2 per ring

		push ebp
		mov ecx, esi
		mov edx, ebx
		call health_bonus
		mov ebp, eax

		mov ecx, dword ptr [ebx + 0x1C]
		jmp [Health_return]
	}
}
