#include "pch.h"
#include "types/HeroClasses.h"
#include "types/HeroSpecs.h"

// Jenova. Lone Hunter: she shares the Offender specialization ID with Ash, whose description lets the hero attack before
// the combat begins. Hers does not: the game's start ATB stays for the other heroes with this ID only.
// The damage and the cheaper attacks of the specialization are in patches/HeroAttackDamage.cpp and HeroSpecLoneHunter.cpp.

void HeroStartAttackFork();

int HeroStartAttack_fork = 0x00BC22AA;       // push 4Ah / call [edx+190h]: IHero has_hero_spec (Offender), ecx = IHero
int HeroStartAttack_return = 0x00BC22B2;     // test al,al: full ATB when true

void JenovaStartAtb_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, HeroStartAttack_fork, 8, HeroStartAttackFork, 0, 0, 0 });
}

static bool __fastcall attacks_first(IHero* hero) {
	if (!hero->has_spec(HERO_SPEC_OFFENDER)) return false;
	int hero_class = hero->hero_class();
	return hero_class != HERO_CLASS_PRESERVE_MIGHT && hero_class != HERO_CLASS_PRESERVE_MAGIC;
}

__declspec(naked) void HeroStartAttackFork() {
	__asm
	{
		call attacks_first
		jmp [HeroStartAttack_return]
	}
}
