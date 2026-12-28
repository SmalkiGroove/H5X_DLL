#include "pch.h"
#include "events/Events.h"
#include "skills/SchoolSpell.h"

// Summoning Magic: a random spell of circle 3 / 4 / 5 is learnt with each rank

static void learnt(MapHero& hero, int mastery) {
	teach_school_spell(hero, NATURAL_SCHOOL, "natural_magic", mastery);
}

SKILL(NaturalMagic) {
	events::on_skill(SKILL_NATURAL_MAGIC, when::skill, learnt);
}
