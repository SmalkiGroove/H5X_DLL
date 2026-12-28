#include "pch.h"
#include "events/Stats.h"
#include "skills/PerLevelStat.h"

// Offense: +1 Attack every 7 / 6 / 5 hero levels

static void per_level(HeroStat& stat) {
	stat.value += per_level_bonus(stat.hero, SKILL_OFFENCE);
}

SKILL(Offence) {
	stats::primary_attack.add(step::flat, per_level);
}
