#include "pch.h"
#include "events/Events.h"

// Dwarven Smithy Hammer: +3 Attack and Defense for the first battle of each day

static const char* const ready = "smithy_hammer";

static void daily(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_DWARVEN_SMITHY_HAMMER) || hero.saved(ready)) return;
	hero.save(ready, 1);
	hero.give_battle_bonus(BONUS_ATTACK, 3);
	hero.give_battle_bonus(BONUS_DEFENSE, 3);
}

static void after_combat(MapHero& hero, const events::CombatEnd&) {
	if (hero.saved(ready)) hero.save(ready, 0);
}

ARTIFACT(DwarvenSmithyHammer) {
	events::on_new_day(when::artifact, daily);
	events::on_after_combat(when::artifact, after_combat);
}
