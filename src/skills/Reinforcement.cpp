#include "pch.h"
#include "events/Events.h"

// Reinforcement: +1 Attack and Defense when learnt and at the start of each week

static const char* const learnt_bonus = "reinforcement";

static void reinforce(MapHero& hero) {
	hero.add_stat(PRIMARY_ATTACK, 1);
	hero.add_stat(PRIMARY_DEFENSE, 1);
}

static void learnt(MapHero& hero, int mastery) {
	if (hero.saved(learnt_bonus)) return;
	hero.save(learnt_bonus, 1);
	reinforce(hero);
}

static void weekly(MapHero& hero) {
	if (hero.skill(PERK_REINFORCEMENT) > 0) reinforce(hero);
}

SKILL(Reinforcement) {
	events::on_skill(PERK_REINFORCEMENT, when::skill, learnt);
	events::on_new_week(when::skill, weekly);
}
