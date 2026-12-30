#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"

// Blood Crystal (each one worn or carried): 250 experience each day, 1 Blood Witch more to recruit each week in the Dungeon
// towns, and at each level up 250 movement points and 10 mana, above the maximums if need be

static int crystals(MapHero& hero) {
	return hero.artifact_count(ARTIFACT_BLOOD_CRYSTAL);
}

static void daily(MapHero& hero) {
	if (int count = crystals(hero)) hero.add_experience(250 * count);
}

static void weekly(MapHero& hero) {
	if (int count = crystals(hero)) hero.add_town_recruits(CREATURE_WITCH, count);
}

static void level_up(MapHero& hero) {
	int count = crystals(hero);
	if (count == 0) return;
	hero.add_move_points(250 * count);
	hero.add_mana(10 * count, true);
}

ARTIFACT(BloodCrystal) {
	events::on_new_day(when::artifact, daily);
	events::on_new_week(when::artifact, weekly);
	events::on_level_up(when::artifact + 1, level_up);    // after the Backpack has restored the movement points
}
