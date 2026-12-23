#include "pch.h"
#include "events/Stats.h"

// RAGE POINTS GAINED AT COMBAT START (rage users only: Stronghold creatures): stats::starting_rage

namespace stats {
	StatEvent<HeroStat> starting_rage;
}

void StartingRageFork();

int StartingRage_fork = 0x008AB32D;    // creature combat start (esi = CCombatCreature, ebp = its combat hero, not null): mov ecx,[ebp+4] / mov edx,[ecx+8]
int StartingRage_return = 0x008AB333;  // hero skill 0xB0 / 0xAE rage checks

void StartingRageHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, StartingRage_fork, 6, StartingRageFork, 0, 0, 0 });
}

// hero_interface = NWorld::ICombatHero (vtable slot 0 = IHero), creature = complete object (ICombatStack at +0xA0)
static void __fastcall add_starting_rage(ICombatHeroInterface* hero_interface, char* creature) {
    HeroStat stat = { hero_interface->hero(), 0 };
    if (!stat.hero) return;
    stats::starting_rage.apply(stat);
    if (stat.value > 0)
        ((ICombatStack*)(creature + 0xA0))->add_rage(stat.value, 0x2710, 1);  // same time / flag as the vanilla skill bonuses below
}

__declspec(naked) void StartingRageFork() {
    __asm
    {
        mov edx, esi
        mov ecx, ebp
        call add_starting_rage

        mov ecx, dword ptr [ebp + 0x4]
        mov edx, dword ptr [ecx + 0x8]
        jmp [StartingRage_return]
    }
}
