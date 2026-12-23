#include "pch.h"
#include "events/Stats.h"

// Spell immunities given by artifacts (stats::spell_immunity, and stats::holy_word_immunity for Holy Word, which
// replaces the vanilla Ring of the Unrepentant). The vanilla ones are kept: Shantiri Moon Disc (Implosion), Plumed Boots
// (Slow), Celestial Justicar Helmet (Blind), Helm of the Dwarven Kings (Berserk).

namespace stats {
	StatEvent<SpellImmunity> spell_immunity;
	StatEvent<HolyWordImmunity> holy_word_immunity;
}

void SpellImmuneFork();
void HolyWordImmuneFork();

// Artifact immunity checks of the spell immunity function: ebx = spell, eax = inventory of the target's hero.
// Vanilla cases follow (spells 9 / 0xC / 0x13 / 0x12 -> artifacts 48 / 49 / 50 / 51), each one pushing
// (artifact, 3, 0) for the shared "immune by artifact" code.
int SpellImmune_fork = 0x0097CE1E;      // cmp ebx,9 / mov ecx,eax
int SpellImmune_return = 0x0097CE23;    // jne (next vanilla case)
int SpellImmune_apply = 0x0097CE7E;     // immune by artifact (args pushed), hit chance = 100

// Holy Word case: eax = inventory of the target's hero, count result tested at the return.
int HolyWordImmune_fork = 0x0097CC2C;   // push 46h / mov ecx,eax / call count_equipped_artifact
int HolyWordImmune_return = 0x0097CC35; // test eax,eax

void SpellImmunityHooks_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, SpellImmune_fork, 5, SpellImmuneFork, 0, 0, 0 });
    assembly_patches.push_back({ PATCH_HOOK, HolyWordImmune_fork, 9, HolyWordImmuneFork, 0, 0, 0 });
}

// Returns the artifact that grants the immunity, or 0 to go on with the vanilla cases.
static int __fastcall spell_immune_artifact(int* inventory, int spell) {
    SpellImmunity rule = { inventory, spell, 0 };
    stats::spell_immunity.apply(rule);
    return rule.artifact;
}

static int __fastcall holy_word_immune(int* inventory) {
    HolyWordImmunity rule = { inventory, 0 };
    stats::holy_word_immunity.apply(rule);
    return rule.artifacts;
}

__declspec(naked) void SpellImmuneFork() {
    __asm
    {
        push eax                        // inventory
        mov ecx, eax
        mov edx, ebx
        call spell_immune_artifact
        test eax, eax
        jne SPELL_IMMUNE_APPLY

        pop eax                         // vanilla cases: replicate overwritten game code
        cmp ebx, 0x9
        mov ecx, eax
        jmp [SpellImmune_return]

    SPELL_IMMUNE_APPLY:
        add esp, 0x4
        push 0
        push 3
        push eax                        // artifact
        jmp [SpellImmune_apply]
    }
}

__declspec(naked) void HolyWordImmuneFork() {
    __asm
    {
        mov ecx, eax
        call holy_word_immune
        jmp [HolyWordImmune_return]
    }
}
