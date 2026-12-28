#include "pch.h"
#include "events/Events.h"

// Infusion: +50 mana at the start of each week, which may exceed the maximum (the +1 Spellpower is the game's grant,
// LearnGrants.cpp)

static void weekly(MapHero& hero) {
	if (hero.skill(PERK_INFUSION) > 0) hero.add_mana(50, true);
}

SKILL(Infusion) {
	events::on_new_week(when::skill, weekly);
}
