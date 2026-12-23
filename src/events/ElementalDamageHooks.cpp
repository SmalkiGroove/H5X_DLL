#include "pch.h"
#include "types/Spells.h"
#include "events/Stats.h"

// Damage of the hero's element spells: the bonuses of artifacts and skills (stats::elemental_damage). The vanilla element
// artifacts (Titan's Trident, Evercold Icicle, Solar Ring, Emerald Slippers) give +20% instead of +50%.

namespace stats {
	StatEvent<ElementalDamage> elemental_damage;
}

void ElemDamageFork();
void ElemDamageForkAlt();

int ElemDamage_fork = 0x00977086;     // after the vanilla element artifacts (hero caster): cmp [esp+10h],0 / jle 0x0097712F
int ElemDamage_return = 0x00977091;
int ElemDamage_end = 0x0097712F;

void ElementalDamageHooks_init(pugi::xml_document& doc) {
    // caster without hero / adventure hero: skip the bonuses, only replay the final check
    assembly_patches.push_back({ HOOK_JE, 0x00976EFE, 6, ElemDamageForkAlt, 0, 0, 0 });
    assembly_patches.push_back({ HOOK_JE, 0x00976F1F, 6, ElemDamageForkAlt, 0, 0, 0 });
    assembly_patches.push_back({ HOOK_JE, 0x00976F3B, 6, ElemDamageForkAlt, 0, 0, 0 });
    // vanilla element artifacts: fmul [0x00E3A3AC] (x1.5) -> fmul [0x00E12F1C]
    assembly_patches.push_back({ PATCH_WRTE, 0x00976F75, 6, nullptr, 0, 0, 0, "D80D1C2FE100" }); // Titan's Trident
    assembly_patches.push_back({ PATCH_WRTE, 0x00976FC4, 6, nullptr, 0, 0, 0, "D80D1C2FE100" }); // Evercold Icicle
    assembly_patches.push_back({ PATCH_WRTE, 0x00977013, 6, nullptr, 0, 0, 0, "D80D1C2FE100" }); // Solar Ring
    assembly_patches.push_back({ PATCH_WRTE, 0x00977062, 6, nullptr, 0, 0, 0, "D80D1C2FE100" }); // Emerald Slippers
    assembly_patches.push_back({ PATCH_HOOK, ElemDamage_fork, 11, ElemDamageFork, 0, 0, 0 });
}

// caster = hero CombatUnit subobject, inventory = its adventure hero inventory, damage = the game's damage value.
// Each bonus is applied in turn and added to the spell tooltip (notify_*_buff), like the vanilla ones.
static void __fastcall elemental_damage_bonuses(ICombatHero* caster, int* inventory, int spell, int* notify_context, int* damage) {
    int element = get_spell_element((int*)spell);
    if (element != ELEMENT_AIR && element != ELEMENT_FIRE && element != ELEMENT_WATER && element != ELEMENT_EARTH) return;
    ElementalDamage stat = { caster, inventory, element, notify_context, damage };
    stats::elemental_damage.apply(stat);
}

// esi = caster (hero CombatUnit subobject), edi = adventure hero inventory, [ebp+4] = spell,
// ebx = notify context, damage int at [esp+0x10]
__declspec(naked) void ElemDamageFork() {
    __asm
    {
        lea eax, dword ptr [esp + 0x10]
        push eax                        // damage
        push ebx                        // notify_context
        push dword ptr [ebp + 0x4]      // spell
        mov edx, edi
        mov ecx, esi
        call elemental_damage_bonuses
        jmp ElemDamageForkAlt
    }
}

// Replayed game code at 0x00977086: no damage left -> skip the rest
__declspec(naked) void ElemDamageForkAlt() {
    __asm
    {
        cmp dword ptr [esp + 0x10], 0x0
        jle ELEMDAMAGE_END
        jmp [ElemDamage_return]
    ELEMDAMAGE_END:
        jmp [ElemDamage_end]
    }
}
