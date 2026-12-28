#include "pch.h"
#include "events/Events.h"

// Empiricism: 500 + 5% of the hero's experience, when learnt and at the start of each week

static const char* const learnt_bonus = "empiricism";

static void study(MapHero& hero) {
	hero.add_experience(500 + (hero.hero->experience() * 5 + 50) / 100);
}

static void learnt(MapHero& hero, int mastery) {
	// The duel mode script gives its own bonus instead
	if (duel_mode(hero.world) || hero.saved(learnt_bonus)) return;
	hero.save(learnt_bonus, 1);
	study(hero);
}

static void weekly(MapHero& hero) {
	if (hero.skill(PERK_EMPIRICISM) > 0) study(hero);
}

SKILL(Empiricism) {
	events::on_skill(PERK_EMPIRICISM, when::skill, learnt);
	events::on_new_week(when::skill, weekly);
}
