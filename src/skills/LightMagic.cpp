#include "pch.h"
#include "events/Events.h"
#include "skills/SchoolSpell.h"

// Light Magic: a random spell of circle 3 / 4 / 5 is learnt with each rank

static void learnt(MapHero& hero, int mastery) {
	teach_school_spell(hero, LIGHT_SCHOOL, "light_magic", mastery);
}

SKILL(LightMagic) {
	events::on_skill(SKILL_LIGHT_MAGIC, when::skill, learnt);
}
