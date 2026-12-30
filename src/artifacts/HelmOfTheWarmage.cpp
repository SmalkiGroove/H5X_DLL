#include "pch.h"
#include "events/Events.h"

// Helm of the Warmage: a new spell at each level up, of a circle up to 2 + level / 5

static void level_up(MapHero& hero) {
	if (!hero.hero->has_artifact(ARTIFACT_HELM_OF_THE_WARMAGE)) return;
	int circle = 2 + hero.level() / 5;
	hero.teach_random_spell(ANY_SCHOOL, 1, circle > 5 ? 5 : circle, true);
}

ARTIFACT(HelmOfTheWarmage) {
	events::on_level_up(when::artifact, level_up);
}
