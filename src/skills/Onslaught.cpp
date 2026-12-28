#include "pch.h"
#include "skills/FirstBattleOfDay.h"

// Onslaught: the army has +2 Initiative and +1 speed for the first combat of each day

static const char* const ready = "onslaught";

static void prepare(MapHero& hero) {
	ready_first_battle(hero, PERK_ONSLAUGHT, ready, BONUS_INITIATIVE, 2, BONUS_SPEED, 1);
}

static void learnt(MapHero& hero, int mastery) {
	prepare(hero);
}

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	used_first_battle(hero, ready);
}

SKILL(Onslaught) {
	events::on_skill(PERK_ONSLAUGHT, when::skill, learnt);
	events::on_new_day(when::skill, prepare);
	events::on_after_combat(when::skill, after_combat);
}
