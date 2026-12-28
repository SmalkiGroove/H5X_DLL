#include "pch.h"
#include "events/Stats.h"

// Secrets of Destruction: +4 Spellpower

static void raise_spellpower(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_SECRETS_OF_DESTRUCT) > 0) stat.value += 4;
}

SKILL(SecretsOfDestruction) {
	stats::primary_spellpower.add(step::flat, raise_spellpower);
}
