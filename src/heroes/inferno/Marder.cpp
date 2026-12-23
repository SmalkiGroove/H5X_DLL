#include "pch.h"
#include "skills/ShatterMagic.h"

// Marder. Mindreaver: Shatter Magic burns twice as much of the enemy hero's mana. No specialization ID in the hero data:
// Marder by name.

static void burn_twice(Battle& battle, const HeroSide& own, int& burn) {
	if (is_hero_named(own.hero, "Marder")) burn *= 2;
}

HERO(Marder) {
	shatter_magic_hero_burn.tune(burn_twice);
}
