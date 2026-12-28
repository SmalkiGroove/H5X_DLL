#include "pch.h"
#include "events/Events.h"

// Ballistics: a free Ballista

static void learnt(MapHero& hero, int mastery) {
	hero.give_war_machine(WAR_MACHINE_BALLISTA);
}

SKILL(Ballistics) {
	events::on_skill(PERK_BALLISTICS, when::skill, learnt);
}
