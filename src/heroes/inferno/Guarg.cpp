#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "skills/Houndmasters.h"

// Guarg. Hound Master: Houndmasters brings Hell Hounds, one more per hero level.

static void hell_hounds(Battle& battle, const HeroSide& own, HoundPack& pack) {
	if (!own.hero->has_spec(HERO_SPEC_HOUNDS)) return;
	pack.creature = CREATURE_HELL_HOUND;
	pack.count += own.hero->level();
}

HERO(Guarg) {
	houndmasters_pack.tune(hell_hounds);
}
