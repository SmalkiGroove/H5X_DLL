#include "pch.h"
#include "skills/Houndmasters.h"

// Arniel. Wolf Tamer: Houndmasters brings two stacks. No specialization ID in the hero data: Arniel by name.

static void two_packs(Battle& battle, const HeroSide& own, HoundPack& pack) {
	if (is_hero_named(own.hero, "Arniel")) pack.stacks = 2;
}

HERO(Arniel) {
	houndmasters_pack.tune(two_packs);
}
