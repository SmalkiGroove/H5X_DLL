#include "pch.h"
#include "events/Stats.h"

// ATB of the hero after casting a spell: what it gets back on top of the vanilla Sorcery value (stats::hero_cast_atb).

namespace stats {
	StatEvent<CastAtb> hero_cast_atb;
}

void AtbResetFork();

int AtbReset_fork = 0x00BBF8D1;    // hero ATB after a cast (Sorcery bonus at [esp+0x1C]), before the set bonuses: mov eax,[esi-7Ch] / lea edi,[esi-7Ch]
int AtbReset_return = 0x00BBF8D7;

void CastAtbHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, AtbReset_fork, 6, AtbResetFork, 0, 0, 0 });
}

// ATB after casting, from the vanilla Sorcery value.
static float __fastcall atb_after_cast(ICombatHero* combat_hero, int spell, float atb) {
    CastAtb stat = { combat_hero->hero(), spell, atb };
    if (stat.hero) stats::hero_cast_atb.apply(stat);
    return stat.atb;
}

// esi = hero CombatUnit subobject (ICombatHero), [ebx+4] = spell ID, ATB after the cast (float) at [esp+0x1C]
__declspec(naked) void AtbResetFork() {
    __asm
    {
        push dword ptr [esp + 0x1C]
        mov ecx, esi
        mov edx, dword ptr [ebx + 0x4]
        call atb_after_cast
        fstp dword ptr [esp + 0x1C]

        mov eax, dword ptr [esi - 0x7C]
        lea edi, dword ptr [esi - 0x7C]
        jmp [AtbReset_return]
    }
}
