#include "pch.h"

// Grants of the game when a skill is applied to a hero (0x00B54770) that didn't match the perk's description:
// - Enlightened: 1500 experience instead of 1000 (the +2 Knowledge matches)
// - Infusion: +1 Spellpower instead of +2, and no +100 mana
// - Lord of the Undead: +3 Knowledge instead of +1 (the +3 Spellpower: src/skills/LordOfTheUndead.cpp)

void LearnGrants_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_INT, 0x00B54918, 4, nullptr, 1500, 0, 0 });   // Enlightened: push 1000
	assembly_patches.push_back({ PATCH_BYTE, 0x00B54961, 1, nullptr, 1, 0, 0 });     // Infusion: push 2 (amount)
	assembly_patches.push_back({ PATCH_NOP, 0x00B54978, 7 });                        // Infusion: add dword [ebp+0x158], 100
	assembly_patches.push_back({ PATCH_BYTE, 0x00B54A41, 1, nullptr, 3, 0, 0 });     // Lord of the Undead: push 1 (amount)
}
