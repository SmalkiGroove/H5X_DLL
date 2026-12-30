#include "pch.h"
#include "events/Events.h"

// Artificer: the Crafted Artifact V1, upgraded to V2 and V3 with the ranks (the creature equipment it allows to create is
// the town's, rank 4 halving its price is still in the mod's script)

static void learnt(MapHero& hero, int mastery) {
	int tier = mastery > 3 ? 3 : mastery;
	int previous = hero.new_ranks("artificer", tier);
	if (previous < 0) return;
	if (previous > 0) {
		// only the hero who still has the artifact gets it upgraded
		int held = ARTIFACT_ARTIFICIER_1 + previous - 1;
		if (!hero.hero->find_artifact(held)) return;
		hero.remove_artifact(held);
	}
	hero.give_artifact(ARTIFACT_ARTIFICIER_1 + tier - 1, true);
}

SKILL(Artificer) {
	events::on_skill(SKILL_ARTIFICIER, when::skill, learnt);
}
