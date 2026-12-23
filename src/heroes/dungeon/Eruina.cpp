#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Stats.h"

// Eruina. Specialization: enemy creatures have -1 luck (the rest of the description is not here).

static void lower_luck(EnemyStat& stat) {
	if (stat.enemy->has_spec(HERO_SPEC_MATRON_SALVO)) stat.value -= 1;
}

HERO(Eruina) {
	stats::creature_luck.add(step::flat, lower_luck);
}
