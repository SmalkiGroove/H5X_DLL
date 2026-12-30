#pragma once

#include "events/Events.h"
#include <vector>

// Gear Up, Heroes' Legacy and Mythology give once a random artifact of their class "from the hero's faction set or a
// neutral set". The pools are those of the mod's artifacts.lua (ARTIFACTS_DATA): change them when a set changes there.
struct ArtifactPool {
	std::vector<int> neutral;
	std::vector<int> faction[8];      // in the game's order of the factions: Haven (3) to Stronghold (10)
};

inline void give_pool_artifact(MapHero& hero, const char* key, const ArtifactPool& pool) {
	if (hero.saved(key)) return;
	hero.save(key, 1);
	std::vector<int> artifacts = pool.neutral;
	int faction = hero_faction(hero.hero) - 3;
	if (faction >= 0 && faction < 8)
		artifacts.insert(artifacts.end(), pool.faction[faction].begin(), pool.faction[faction].end());
	if (!artifacts.empty()) hero.give_artifact(artifacts[hero.random((int)artifacts.size())]);
}
