#include "pch.h"
#include "events/Events.h"

// Sentinel's Helm: after a level up, +2 Attack, Defense and Morale until the hero's next battle

static void level_up(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_SENTINELS_HELM)) return;
	hero.give_battle_bonus(BONUS_ATTACK, 2);
	hero.give_battle_bonus(BONUS_DEFENSE, 2);
	hero.give_battle_bonus(BONUS_MORALE, 2);
}

ARTIFACT(SentinelsHelm) {
	events::on_level_up(when::artifact, level_up);
}
