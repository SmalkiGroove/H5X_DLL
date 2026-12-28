#include "pch.h"
#include "events/Stats.h"
#include "skills/PerLevelStat.h"

// Voice: +1 Spellpower every 7 / 6 / 5 hero levels

static void per_level(HeroStat& stat) {
	stat.value += per_level_bonus(stat.hero, SKILL_VOICE);
}

SKILL(Voice) {
	stats::primary_spellpower.add(step::flat, per_level);
}
