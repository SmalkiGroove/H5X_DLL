#include "pch.h"
#include "events/Stats.h"

// Mana cost of the hero's spells: the artifacts and skills that lower it (stats::hero_mana_cost).

namespace stats {
	StatEvent<ManaCost> hero_mana_cost;
}

void ManaCostFork();

int ManaCost_fork = 0x00A348D8;
int ManaCost_return = 0x00A348E7;

void ManaCostHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, ManaCost_fork, 15, ManaCostFork, 0, 0, 0 });
}

static int __stdcall mana_cost(IHero* hero, int* spell, int cost, int magister) {
    ManaCost stat = { hero, spell, cost, magister != 0 };
    stats::hero_mana_cost.apply(stat);
    return stat.cost;
}

// ebx = casting IHero, edi = spell, esi = mana cost, eax = Ring of the Magister count (vanilla halving replaced)
__declspec(naked) void ManaCostFork() {
    __asm
    {
        push eax
        push esi
        push edi
        push ebx
        call mana_cost
        mov esi, eax
        mov dword ptr ss: [esp + 0x10], esi
        jmp [ManaCost_return]
    }
}
