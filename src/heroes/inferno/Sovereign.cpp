#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Stats.h"

// Sovereign. Specialization: enemy creatures have -1 morale (the rest of the description is not here).

static void lower_morale(EnemyStat& stat) {
	if (stat.enemy->has_spec(HERO_SPEC_DEMON_HUNTER)) stat.value -= 1;
}

HERO(Sovereign) {
	stats::creature_morale.add(step::flat, lower_morale);
}
