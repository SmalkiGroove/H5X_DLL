#include "pch.h"
#include "events/Stats.h"

// (190) Celestial Justicar Armor: -25% melee damage taken

static void damage(DamageFactor& stat) {
	if (stat.hero->has_artifact(ARTIFACT_CELESTIAL_JUSTICAR_ARMOR)) stat.value *= 0.75f;
}

ARTIFACT(CelestialJusticarArmor) {
	stats::melee_damage_taken.add(step::percent, damage);
}
