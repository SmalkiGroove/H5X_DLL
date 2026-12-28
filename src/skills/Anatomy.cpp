#include "pch.h"
#include "events/Events.h"

// First Aid (perk): a free First Aid Tent

static void learnt(MapHero& hero, int mastery) {
	hero.give_war_machine(WAR_MACHINE_FIRST_AID_TENT);
}

SKILL(Anatomy) {
	events::on_skill(PERK_ANATOMY, when::skill, learnt);
}
