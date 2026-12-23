#include "pch.h"
#include "events/Stats.h"

// Courage: attacks deal -mastery% damage per morale point of the defender (negative morale increases it)

static void damage(DamageTaken& stat) {
	IHero* hero = stat.hero->hero();
	int courage = hero ? hero->skill_mastery(SKILL_COURAGE) : 0;
	if (courage != 0) stat.value *= 1.0f - courage * 0.01f * stat.defender->morale();
}

SKILL(Courage) {
	stats::damage_taken.add(step::percent, damage);
}
