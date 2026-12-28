#include "pch.h"
#include "events/Stats.h"

// Stamina: the creatures of the hero's army have 10% more health, rounded up

static void raise_health(HealthStat& stat) {
	if (stat.hero->skill_mastery(PERK_STAMINA) > 0) stat.value += (stat.base_health + 9) / 10;
}

SKILL(Stamina) {
	stats::creature_health.add(step::flat, raise_health);
}
