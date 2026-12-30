#include "pch.h"
#include "events/Events.h"

// Warmage set (27), 5 pieces: at each level up +1 Spellpower and Knowledge, and +1 to every primary attribute for each
// magic school at expert

static void level_up(MapHero& hero) {
	if (hero.hero->artifact_set_count(ARTIFACT_SET_WARMAGE) < 5) return;
	int experts = 0;
	for (int school : { SKILL_DESTRUCTIVE_MAGIC, SKILL_DARK_MAGIC, SKILL_LIGHT_MAGIC, SKILL_NATURAL_MAGIC }) {
		if (hero.skill(school) >= 3) experts++;
	}
	hero.add_stat(PRIMARY_SPELLPOWER, 1 + experts);
	hero.add_stat(PRIMARY_KNOWLEDGE, 1 + experts);
	if (experts == 0) return;
	hero.add_stat(PRIMARY_ATTACK, experts);
	hero.add_stat(PRIMARY_DEFENSE, experts);
}

ARTIFACT_SET(WarmageSet) {
	events::on_level_up(when::artifact, level_up);
}
