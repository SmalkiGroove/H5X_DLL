#include "pch.h"
#include "events/Stats.h"
#include "skills/PerLevelStat.h"

// Defense: +1 Defense every 7 / 6 / 5 hero levels

static void per_level(HeroStat& stat) {
	stat.value += per_level_bonus(stat.hero, SKILL_DEFENSE);
}

SKILL(Defense) {
	stats::primary_defense.add(step::flat, per_level);
}
