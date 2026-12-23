#include "pch.h"
#include "events/Stats.h"

// Magic proof of a hero's units: the damage factor of the spells against them (stats::spell_proof).

namespace stats {
	StatEvent<SpellProof> spell_proof;
}

void SpellProofFork();

int SpellProof_fork = 0x0097AFC0;
int SpellProof_return = 0x0097AFC7;

void SpellProofHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, SpellProof_fork, 7, SpellProofFork, 0, 0, 0 });
}


static void __fastcall apply_spell_proof(IHero* defender, ICombatUnit* target, float* damage_factor, int* notified) {
    SpellProof stat = { defender, target, notified, damage_factor };
    stats::spell_proof.apply(stat);
}

// ebx = defending IHero (not null), edi = target unit (may be 0), ebp = spell, [esp+0x48] = damage factor,
// [esp+0x4C] = unit notified of the artifact buffs
__declspec(naked) void SpellProofFork() {
    __asm
    {
        push dword ptr [esp + 0x4C]     // notified
        lea eax, [esp + 0x4C]
        push eax                        // damage factor ([esp+0x48] before the push)
        mov edx, edi
        mov ecx, ebx
        call apply_spell_proof

        mov ecx, ebp
        call [get_spell_school]
        jmp [SpellProof_return]
    }
}
