#pragma once

#include "structs/Hero.h"

// +1 every 7 / 6 / 5 hero levels with the rank of a skill, 0 without it
inline int per_level_bonus(IHero* hero, int skill) {
	int mastery = hero->skill_mastery(skill);
	return mastery > 0 ? hero->level() / (8 - mastery) : 0;
}
