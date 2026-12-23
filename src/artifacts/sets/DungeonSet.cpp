#include "pch.h"
#include "types/Abilities.h"
#include "types/Artifacts.h"
#include "types/HeroClasses.h"
#include "types/Spells.h"
#include "events/Stats.h"
#include "events/Events.h"

// DUNGEON ARTIFACT SET (16)
// 4: hero's effective spellpower is doubled for dark magic spells (stats::hero_spellpower), and the hero
//    learns the dark spells of tiers 1 to 3 (events::on_equip), usable without mastery
// 4 Dungeon: the hero has the perk SPEC_DARKNESS_AFFINITY (47): Slow and Confusion become SPELL_MASS_SLOW and
//   SPELL_MASS_FORGETFULNESS in the spellbook. Hook below: the hero's skill mastery reports the perk as learnt.
// 6: hero's creatures are immune to Curse of the Netherworld (UnholyWordImmunitiesFix.cpp) and get +2 initiative
// 6 Dungeon: hero's dark elves (base creature 71, 73, 77, 81 and their upgrades) are immune to mind control
//   (shared has_ability hook, events/AbilityHooks.cpp)

void DungeonDarknessAffinityFork();

// func_GetHeroSkillMastery (IHero vtable +0x174, 0x00B4D150, ecx = IHero, ret 4). Not func_GetHeroSkillMasteryKnown
// (0x00B4D0B0): its `this` is the CHero object at IHero - 0x1C (the level-up skill choices call it directly).
int DungeonDarknessAffinity_fork = 0x00B4D150;    // push ebx / mov ebx,[esp+8]
int DungeonDarknessAffinity_return = 0x00B4D155;  // test ebx,ebx

static const float dungeon_initiative = 2.0f;
// Dark spells of tiers 1 to 3 (game_data/lua/scripts/game/spells.lua, SPELLS_BY_SCHOOL / SPELLS_BY_TIER)
static const int dungeon4_spells[] = {
	SPELL_CURSE, SPELL_SLOW, SPELL_DISRUPTING_RAY, SPELL_PLAGUE, SPELL_WEAKNESS, SPELL_SORROW,
};
static const int dungeon_dark_elves[] = { 71, 73, 77, 81 };  // base creatures

void ArtfsetDungeon_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, DungeonDarknessAffinity_fork, 5, DungeonDarknessAffinityFork, 0, 0, 0 });
}

static int dungeon_pieces(IHero* hero) {
	return hero ? hero->artifact_set_count(ARTIFACT_SET_DUNGEON) : 0;
}

static bool is_dungeon_class(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_DUNGEON_MIGHT || hero_class == HERO_CLASS_DUNGEON_MAGIC;
}

static void teach_spells(IHero* hero) {
	if (dungeon_pieces(hero) < 4) return;
	for (int spell : dungeon4_spells)
		hero->learn_spell(spell, true);
}

static void double_dark_spellpower(HeroSpellpower& stat) {
	if (stat.spell && get_spell_school(stat.spell) == SPELL_SCHOOL_DARK && dungeon_pieces(stat.hero) >= 4) stat.value *= 2;
}

// Called by the skill mastery hook for SPEC_DARKNESS_AFFINITY (no skill mastery call inside: no recursion)
static int __fastcall dungeon_darkness_affinity(IHero* hero) {
	return dungeon_pieces(hero) >= 4 && is_dungeon_class(hero);
}

static void unholy_word_immunity(UnitRule& rule) {
	if (dungeon_pieces(owner_hero(rule.unit)) >= 6) rule.value = true;
}

static void raise_initiative(HeroRate& stat) {
	if (dungeon_pieces(stat.hero) >= 6) stat.value += dungeon_initiative;
}

static bool is_dark_elf(ICombatUnit* unit) {
	ICreature* creature = ((ICombatCreature*)unit)->creature();
	if (!creature) return false;
	int base = creature->base_type_id();
	for (int id : dungeon_dark_elves)
		if (base == id) return true;
	return false;
}

// Ability 19, through the shared has_ability hook (events/AbilityHooks.cpp, after Sandro's Cloak)
static int artfset_dungeon_ability(ICombatUnit* unit, int ability) {
	if (ability != ABILITY_IMMUNITY_TO_MIND_CONTROL) return 0;
	IHero* hero = owner_hero(unit);
	if (dungeon_pieces(hero) < 6 || !is_dungeon_class(hero)) return 0;
	return is_dark_elf(unit);
}

// ecx = IHero, [esp+4] = skill. The perk counts as learnt (mastery 1); the spellbook refresh (0x00B53B10, run by
// func_CheckArtifactPassiveEffects / func_GainNewPerk / func_RemoveHeroSkill) then adds or removes the mass spells.
__declspec(naked) void DungeonDarknessAffinityFork() {
	__asm
	{
		cmp dword ptr [esp + 0x4], SPEC_DARKNESS_AFFINITY
		jne DARKNESS_AFFINITY_VANILLA
		push ecx
		call dungeon_darkness_affinity
		pop ecx
		test eax, eax
		jz DARKNESS_AFFINITY_VANILLA
		mov eax, 1
		ret 4

	DARKNESS_AFFINITY_VANILLA:
		push ebx
		mov ebx, dword ptr [esp + 0x8]
		jmp [DungeonDarknessAffinity_return]
	}
}

static void grant_ability(ListAbilityQuery& rule) {
	if (artfset_dungeon_ability(rule.unit, rule.ability)) rule.granted = true;
}

ARTIFACT_SET(DungeonSet) {
	stats::creature_list_ability.add(step::rule, grant_ability);
	stats::hero_spellpower.add(step::percent + 1, double_dark_spellpower);
	stats::unholy_word_immunity.add(step::rule, unholy_word_immunity);
	events::on_equip(when::passive + 1, teach_spells);
	stats::creature_initiative.add(step::flat, raise_initiative);
}
