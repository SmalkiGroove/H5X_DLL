#include "pch.h"
#include "events/Stats.h"
#include "types/Spells.h"

// (123) Obsidian Armor: immune to Armageddon

static void immunity(SpellImmunity& rule) {
	rule.by_artifact(SPELL_ARMAGEDDON, ARTIFACT_OBSIDIAN_ARMOR);
}

ARTIFACT(ObsidianArmor) {
	stats::spell_immunity.add(step::rule, immunity);
}
