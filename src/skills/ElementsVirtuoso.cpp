#include "pch.h"
#include "events/Stats.h"
#include "skills/ElementsVirtuoso.h"

// Elements Virtuoso: +0.25 initiative to the hero per element cast this combat (its damage bonus is in
// events/ElementalDamageHooks.cpp).

struct ElementalVirtuosoState {
    ICombatHero* combatHero;
    bool elem[5];
};

static ElementalVirtuosoState elementalVirtuosoSlots[2] = {
    {nullptr, {false, false, false, false, false}},
    {nullptr, {false, false, false, false, false}}
};

static int elementalVirtuosoGetSlot(ICombatHero* combatHero) {
    if (elementalVirtuosoSlots[0].combatHero == combatHero) return 0;
    else if (elementalVirtuosoSlots[1].combatHero == combatHero) return 1;
    else if (elementalVirtuosoSlots[0].combatHero == nullptr) {
        elementalVirtuosoSlots[0].combatHero = combatHero;
        return 0;
    }
    else if (elementalVirtuosoSlots[1].combatHero == nullptr) {
        elementalVirtuosoSlots[1].combatHero = combatHero;
        return 1;
    }
    return -1;
}

void __stdcall elementalVirtuoso_reset() {
    elementalVirtuosoSlots[0] = { nullptr, {false, false, false, false, false} };
    elementalVirtuosoSlots[1] = { nullptr, {false, false, false, false, false} };
}

int __fastcall elementVirtuoso_check(ICombatHero* combatHero) {
    int stacks = 0;
    if (combatHero->has_perk(PERK_ELEMENTS_VIRTUOSO)) {
        int slot = elementalVirtuosoGetSlot(combatHero);
        if (slot != -1) {
            for (int i = 1; i < 5; i++) {
                if (elementalVirtuosoSlots[slot].elem[i]) stacks++;
            }
        }
    }
    return stacks;
}

void __fastcall elementVirtuoso_cast(ICombatUnit* caster, int spellElement) {
    if (spellElement != 0) {
        if (caster->unit_kind() == 2) {
            ICombatHero* combatHero = (ICombatHero*)caster;
            if (combatHero->has_perk(PERK_ELEMENTS_VIRTUOSO)) {
                int slot = elementalVirtuosoGetSlot(combatHero);
                if (slot != -1) {
                    elementalVirtuosoSlots[slot].elem[spellElement] = true;
                }
            }
        }
	}
}



void ElementsVirtuosoFork1();
void ElementsVirtuosoFork2();

int ElementsVirtuoso_fork1 = 0x004D8C36;
int ElementsVirtuoso_return1 = 0x004D8C3B;
int ElementsVirtuoso_fork2 = 0x0097E89F;
int ElementsVirtuoso_return2 = 0x0097E8A4;

void ElementsVirtuoso_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, ElementsVirtuoso_fork1, 5, ElementsVirtuosoFork1, 0, 0, 0 });
    assembly_patches.push_back({ PATCH_HOOK, ElementsVirtuoso_fork2, 5, ElementsVirtuosoFork2, 0, 0, 0 });
}

__declspec(naked) void ElementsVirtuosoFork1() {
    __asm
    {
        pushad
        call elementalVirtuoso_reset
        popad
        mov eax, dword ptr [esi]
        call dword ptr [eax]CombatArmy_vtable.get_combat_hero
		jmp[ElementsVirtuoso_return1]
    }
}

__declspec(naked) void ElementsVirtuosoFork2() {
    __asm
    {
        mov eax, dword ptr ss: [esp + 0x28]
        mov ecx, dword ptr [eax + 0x4]
        call[get_spell_id]
        mov ecx, eax
        call[get_spell_element]
        mov edx, eax
        mov eax, dword ptr ss: [esp + 0x28]
        mov ecx, dword ptr [eax + 0x14]
        call elementVirtuoso_cast

        pop edi
        pop esi
        mov eax, ebp
        pop ebp
        jmp[ElementsVirtuoso_return2]
    }
}

static void raise_initiative(HeroInitiative& stat) {
	stat.value += 0.25f * elementVirtuoso_check(stat.combat_hero);
}

static void elemental_damage(ElementalDamage& stat) {
	int elements = elementVirtuoso_check(stat.caster);
	if (!elements) return;
	stat.scale(1.0 + elements * (double)0.1f);
	notify_skill_buff(stat.notify_context, 1, PERK_ELEMENTS_VIRTUOSO, 0, 0);
}

SKILL(ElementsVirtuoso) {
	stats::elemental_damage.add(step::percent + 3, elemental_damage);
	stats::hero_initiative.add(step::flat + 10, raise_initiative);
}
