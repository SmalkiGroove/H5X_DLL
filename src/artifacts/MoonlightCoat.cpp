#include "pch.h"
#include "events/Stats.h"

// (186) Moonlight Coat: -25% mana

static void mana_cost(ManaCost& stat) {
	if (stat.hero->has_artifact(ARTIFACT_MOONLIGHT_COAT)) stat.cost -= stat.cost / 4;
}

ARTIFACT(MoonlightCoat) {
	stats::hero_mana_cost.add(mana_step::coat, mana_cost);
}
