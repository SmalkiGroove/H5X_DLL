#include "pch.h"
#include "events/Stats.h"
#include "skills/PerLevelStat.h"

// Learning: +1 Knowledge every 7 / 6 / 5 hero levels

static void per_level(HeroStat& stat) {
	stat.value += per_level_bonus(stat.hero, SKILL_LEARNING);
}

SKILL(Learning) {
	stats::primary_knowledge.add(step::flat, per_level);
}
