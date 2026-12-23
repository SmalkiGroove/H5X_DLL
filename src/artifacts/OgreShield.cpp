#include "pch.h"
#include "events/Stats.h"

// (197) Ogre Shield: enemy creatures have -25% attack.

static void lower_attack(CreatureStat& stat) {
	if (stat.enemy && stat.enemy->has_artifact(ARTIFACT_OGRE_SHIELD)) stat.value = (int)(stat.value * 0.75f);
}

ARTIFACT(OgreShield) {
	stats::creature_attack.add(step::percent, lower_attack);
}
