#include "pch.h"
#include "events/Stats.h"

// (196) Ogre Club: enemy creatures have -25% defense.

static void lower_defense(CreatureStat& stat) {
	if (stat.enemy && stat.enemy->has_artifact(ARTIFACT_OGRE_CLUB)) stat.value = (int)(stat.value * 0.75f);
}

ARTIFACT(OgreClub) {
	stats::creature_defense.add(step::percent, lower_defense);
}
