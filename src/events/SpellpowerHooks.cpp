#include "pch.h"
#include "types/Spells.h"
#include "events/Stats.h"

// Spellpower of the hero: the bonuses for one spell (stats::spell_power_bonus), then the multipliers of the final value,
// after every flat bonus and buff and before the >= 1 clamp (stats::hero_spellpower).

namespace stats {
	StatEvent<SpellPowerBonus> spell_power_bonus;
	StatEvent<HeroSpellpower> hero_spellpower;
}

void EffectiveSpellpowerFork();
void SpellpowerMultiplierFork();

int EffectiveSpellpower_fork = 0x00BC0582;    // end of the hero spellpower for a spell, before buff 0x14D: mov ecx,[esi+4] / mov edx,[ecx+8]
int EffectiveSpellpower_return = 0x00BC0588;
int SpellpowerMultiplier_fork = 0x00BC05A2;    // end of the hero spellpower for a spell, after buff 0x14D: cmp ebx,1 / mov eax,ebx
int SpellpowerMultiplier_return = 0x00BC05A7;  // jg (flags of the cmp)

void SpellpowerHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, EffectiveSpellpower_fork, 6, EffectiveSpellpowerFork, 0, 0, 0 });
    assembly_patches.push_back({ PATCH_HOOK, SpellpowerMultiplier_fork, 5, SpellpowerMultiplierFork, 0, 0, 0 });
}


// Spellpower added by the element power perks. Like the vanilla bonuses of this function, it stores the new
// value in the game's copy (spellpower_slot) and adds the perk to the tooltip (notify_skill_buff).
// Like the vanilla bonuses of this function, a bonus stores the new value in the game's copy and names itself in the tooltip.
static int __fastcall element_power_bonus(ICombatHero* hero, int spell, int spellpower, int* notify_context, int* spellpower_slot) {
    if (!spell) return 0;  // no spell context
    SpellPowerBonus stat = { hero, spell, spellpower, spellpower_slot, notify_context };
    stats::spell_power_bonus.apply(stat);
    return stat.spellpower - spellpower;
}

// Final spellpower for the spell. hero_unit = hero CombatUnit subobject, spell = spell ref (0 without spell context).
static int __fastcall multiplied_spellpower(ICombatUnit* hero_unit, int* spell, int spellpower) {
    HeroSpellpower stat = { owner_hero(hero_unit), spell, spellpower };
    if (stat.hero) stats::hero_spellpower.apply(stat);
    return stat.value;
}

// esi = hero complete object (vbptr at esi+4), edi = spell (0 without spell context), ebx = spellpower,
// ebp = notify context, [esp+0x10] = the game's copy of the spellpower
__declspec(naked) void EffectiveSpellpowerFork() {
    __asm
    {
        lea eax, dword ptr [esp + 0x10]
        push eax                                // spellpower_slot
        push ebp                                // notify_context
        push ebx                                // spellpower
        mov edx, edi                            // spell
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [eax + 0x8]
        lea ecx, dword ptr [ecx + esi + 0x4]    // ICombatHero (CombatUnit subobject)
        call element_power_bonus
        add ebx, eax

        mov ecx, dword ptr [esi + 0x4]
        mov edx, dword ptr [ecx + 0x8]
        jmp [EffectiveSpellpower_return]
    }
}

// esi = hero CombatUnit subobject (lea esi,[edx+esi+4] at 0x00BC058C), edi = spell ref (0 without spell),
// ebx = spellpower. Replays cmp ebx,1 / mov eax,ebx for the clamp after the return.
__declspec(naked) void SpellpowerMultiplierFork() {
    __asm
    {
        push ebx                                // spellpower
        mov edx, edi
        mov ecx, esi
        call multiplied_spellpower
        mov ebx, eax

        cmp ebx, 0x1
        mov eax, ebx
        jmp [SpellpowerMultiplier_return]
    }
}
