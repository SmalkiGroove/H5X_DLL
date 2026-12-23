#include "pch.h"
#include "events/Stats.h"

// Arcane Protection: attacks deal -0.5% damage per point of the hero's total spellpower

static void damage(DamageTaken& stat) {
	if (!stat.hero->has_perk(PERK_ARCANE_PROTECTION)) return;
	int half_spellpower = stat.hero->spellpower() >> 1;
	if (half_spellpower != 0) stat.value *= 1.0f - half_spellpower * 0.01f;
}

SKILL(ArcaneProtection) {
	stats::damage_taken.add(step::percent + 1, damage);
}
