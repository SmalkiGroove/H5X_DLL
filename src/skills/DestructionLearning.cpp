#include "pch.h"
#include "types/Spells.h"
#include "events/Stats.h"

// Destruction Learning: +2 more Knowledge while the hero knows every destructive spell of circle 1 to 3 (the first +2 and
// the spell are the game's own grant)

static void second_bonus(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_DESTRUCTION_LEARNING) == 0) return;
	for (int spell : { SPELL_MAGIC_ARROW, SPELL_LIGHTNING_BOLT, SPELL_ICE_BOLT, SPELL_STONE_SPIKES, SPELL_FIREBALL,
			SPELL_FROST_RING }) {
		if (!stat.hero->knows_spell(spell)) return;
	}
	stat.value += 2;
}

SKILL(DestructionLearning) {
	stats::primary_knowledge.add(step::flat, second_bonus);
}
