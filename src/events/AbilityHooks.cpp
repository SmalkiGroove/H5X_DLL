#include "pch.h"
#include "types/Abilities.h"
#include "events/Stats.h"

// Abilities creatures get, or lose, from other sources (heroes' perks, artifacts, sets): stats::creature_ability before
// the game's special cases, stats::creature_list_ability before the creature's own ability list.

namespace stats {
	StatEvent<AbilityQuery> creature_ability;
	StatEvent<ListAbilityQuery> creature_list_ability;
}

// func_CombatCreature_HasAbility (0x008A34C0, CombatUnit +0x28C): ebp = creature CombatUnit subobject,
// esi = ability, edi = 0, ebx = hero whose Sandro's Cloak cancels mind immunity, [esp+0x1C] = owner IHero.

void CreatureAbilitiesFork();
void ArtfsetAbilityFork();

int CreatureAbilities_fork = 0x008A361C;     // after the forced lists, before the vanilla special cases: cmp esi,0A5h
int CreatureAbilities_return = 0x008A3622;   // jne: vanilla special cases

int CreatureAbilities_native = 0x008A3838;   // creature's own ability list
int CreatureAbilities_enable = 0x008A3688;   // return true
int CreatureAbilities_disable = 0x008A36B9;  // return false
int ArtfsetAbility_return = 0x008A383D;      // after the 5 bytes replaced at CreatureAbilities_native

void AbilityHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, CreatureAbilities_fork, 6, CreatureAbilitiesFork, 0, 0, 0 });
    assembly_patches.push_back({ PATCH_HOOK, CreatureAbilities_native, 5, ArtfsetAbilityFork, 0, 0, 0 });
}

enum AbilityOverride {
    ABILITY_VANILLA = 0,  // continue with the vanilla special cases
    ABILITY_NATIVE = 1,   // skip to the creature's own ability list
    ABILITY_GRANTED = 2,
    ABILITY_REMOVED = 3,
};




static int __fastcall creature_ability_override(ICombatCreature* unit, int ability, IHero* own_hero, IHero* sandro_hero) {
    AbilityQuery rule = { unit, own_hero, sandro_hero, ability, false, false };
    stats::creature_ability.apply(rule);
    if (rule.removed) return ABILITY_REMOVED;
    if (rule.granted) return ABILITY_GRANTED;
    // the vanilla mind immunity case (0x008A3694, Sandro's Cloak) is replaced by the rules above
    if (ability == ABILITY_IMMUNITY_TO_MIND_CONTROL) return ABILITY_NATIVE;
    return ABILITY_VANILLA;
}

static int __fastcall list_has_ability(ICombatUnit* unit, int ability) {
    ListAbilityQuery rule = { unit, ability, false };
    stats::creature_list_ability.apply(rule);
    return rule.granted;
}

__declspec(naked) void CreatureAbilitiesFork() {
    __asm
    {
        push ebx                        // sandro_hero
        push dword ptr [esp + 0x20]     // own_hero ([esp+0x1C] before the first push)
        mov edx, esi
        mov ecx, ebp
        call creature_ability_override
        cmp eax, 0x2                    // ABILITY_GRANTED
        je ABILITIES_RETURN_TRUE
        cmp eax, 0x3                    // ABILITY_REMOVED
        je ABILITIES_RETURN_FALSE
        cmp eax, 0x1                    // ABILITY_NATIVE
        je ABILITIES_CHECK_NATIVE

        cmp esi, 0xA5                   // replayed: Hold Ground
        jmp [CreatureAbilities_return]

    ABILITIES_CHECK_NATIVE:
        jmp [CreatureAbilities_native]

    ABILITIES_RETURN_TRUE:
        jmp [CreatureAbilities_enable]

    ABILITIES_RETURN_FALSE:
        jmp [CreatureAbilities_disable]
    }
}

// Hook at CreatureAbilities_native (native ability lookup: mov ecx,[ebp-20h] / cmp ecx,edi).
__declspec(naked) void ArtfsetAbilityFork() {
    __asm
    {
        mov ecx, ebp
        mov edx, esi
        call list_has_ability
        test eax, eax
        je ARTFSET_ABILITY_NATIVE
        jmp [CreatureAbilities_enable]

    ARTFSET_ABILITY_NATIVE:
        mov ecx, dword ptr [ebp - 0x20]
        cmp ecx, edi
        jmp [ArtfsetAbility_return]
    }
}
