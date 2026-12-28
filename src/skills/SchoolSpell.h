#pragma once

#include "adventure/AdventureActions.h"

// A magic school teaches a random spell of its new circle at each rank (circle 3, 4, 5)
inline void teach_school_spell(MapHero& hero, SpellSchool school, const char* key, int mastery) {
	if (hero.new_ranks(key, mastery) >= 0) hero.teach_random_spell(school, mastery + 2, mastery + 2);
}
