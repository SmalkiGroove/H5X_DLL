#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"

// Spiritism: spells of any school up to circle 3 / 4 / 5: one with each rank, one every two hero levels; +10 / 20 / 30
// mana each day

// The school a shaman leans to (half of the spells)
static SpellSchool affinity(IHero* hero) {
	if (hero->has_spec(HERO_SPEC_WYVERN_TAMER)) return NATURAL_SCHOOL;
	if (hero->has_spec(HERO_SPEC_STORMCALLER)) return DESTRUCTIVE_SCHOOL;
	if (hero->has_spec(HERO_SPEC_PRUDENT)) return DARK_SCHOOL;
	if (hero->has_spec(HERO_SPEC_EMPIRIC)) return LIGHT_SCHOOL;
	return ANY_SCHOOL;
}

static void learnt(MapHero& hero, int mastery) {
	int previous = hero.new_ranks("spiritism", mastery);
	if (previous < 0) return;
	for (int rank = previous + 1; rank <= mastery; rank++) {
		SpellSchool school = hero.level() % 2 ? affinity(hero.hero) : ANY_SCHOOL;
		hero.teach_random_spell(school, rank + 2, rank + 2, true);
	}
}

static void level_up(MapHero& hero) {
	int mastery = hero.skill(SKILL_SPIRITISM);
	if (mastery == 0 || hero.level() % 2) return;
	SpellSchool school = hero.level() % 4 ? affinity(hero.hero) : ANY_SCHOOL;
	hero.teach_random_spell(school, 1, mastery + 2, true);
}

static void daily(MapHero& hero) {
	int mastery = hero.skill(SKILL_SPIRITISM);
	if (mastery > 0) hero.add_mana(10 * mastery);
}

SKILL(Spiritism) {
	events::on_skill(SKILL_SPIRITISM, when::skill, learnt);
	events::on_level_up(when::skill, level_up);
	events::on_new_day(when::skill, daily);
}
