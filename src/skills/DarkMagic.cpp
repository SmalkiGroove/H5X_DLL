#include "pch.h"
#include "events/Events.h"
#include "skills/SchoolSpell.h"

// Dark Magic: a random spell of circle 3 / 4 / 5 is learnt with each rank

static void learnt(MapHero& hero, int mastery) {
	teach_school_spell(hero, DARK_SCHOOL, "dark_magic", mastery);
}

SKILL(DarkMagic) {
	events::on_skill(SKILL_DARK_MAGIC, when::skill, learnt);
}
