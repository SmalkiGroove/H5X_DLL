#include "pch.h"
#include "skills/FirstBattleOfDay.h"

// War Path: 250 movement points after every victory. +2 Attack and Defense for the first battle of each day, and 500
// more movement points after winning it.

static const char* const ready = "warpath";

static void prepare(MapHero& hero) {
	ready_first_battle(hero, PERK_WAR_PATH, ready, BONUS_ATTACK, 2, BONUS_DEFENSE, 2);
}

static void learnt(MapHero& hero, int mastery) {
	prepare(hero);
}

// The game's own 250 are switched off (AdventureHooks.cpp), so one sign shows the whole gain
static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	bool first_battle = used_first_battle(hero, ready);
	if (combat.won && hero.skill(PERK_WAR_PATH) > 0) hero.add_move_points(first_battle ? 750 : 250);
}

SKILL(WarPath) {
	events::on_skill(PERK_WAR_PATH, when::skill, learnt);
	events::on_new_day(when::skill, prepare);
	events::on_after_combat(when::skill, after_combat);
}
