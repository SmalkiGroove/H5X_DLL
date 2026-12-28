#include "pch.h"
#include "events/Events.h"
#include "skills/SchoolSpell.h"

// Destructive Magic: a random spell of circle 3 / 4 / 5 is learnt with each rank

static void learnt(MapHero& hero, int mastery) {
	teach_school_spell(hero, DESTRUCTIVE_SCHOOL, "destructive_magic", mastery);
}

SKILL(DestructiveMagic) {
	events::on_skill(SKILL_DESTRUCTIVE_MAGIC, when::skill, learnt);
}
