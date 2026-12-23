#include "pch.h"
#include "events/Stats.h"

// (47) Ring of the Magister: -4 mana (instead of the vanilla halving)

static void mana_cost(ManaCost& stat) {
	if (stat.magister) stat.cost = at_least_one(stat.cost - 4);
}

ARTIFACT(RingOfTheMagister) {
	stats::hero_mana_cost.add(mana_step::flat, mana_cost);
}
