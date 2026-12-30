#include "pch.h"
#include "events/Events.h"
#include "skills/ArtifactGift.h"

// Gear Up: a random minor artifact of the faction set or a neutral set; each week 400 gold per minor artifact worn

// The pool, from the mod's artifacts.lua: the neutral sets, then each faction set
static const ArtifactPool pool = {
	{
		ARTIFACT_NECKLACE_OF_THE_EAGLE, ARTIFACT_EVERCOLD_ICICLE, ARTIFACT_BOOTS_OF_THE_OPEN_ROAD,
		ARTIFACT_CURSED_RING, ARTIFACT_TUNIC_OF_CARVED_FLESH, ARTIFACT_FROZEN_HEART, ARTIFACT_REGAL_ARMOUR,
		ARTIFACT_ELDENAS_RED_SCARF, ARTIFACT_ELDENAS_RED_COAT, ARTIFACT_VIKING_SHIELD,
		ARTIFACT_FORTUNE_BAND_OF_THE_SAINT, ARTIFACT_ANKH_OF_THE_SAINT, ARTIFACT_VIZIRS_CAP, ARTIFACT_PLUNDERER_VEST,
		ARTIFACT_PLUNDERER_SHOES, ARTIFACT_BACKPACK_OF_THE_OPEN_ROAD, ARTIFACT_VIZIRS_SCIMITAR,
		ARTIFACT_PALACE_SHOES, ARTIFACT_SHIELD_OF_THE_WOLF, ARTIFACT_STAFF_OF_THE_LYRE, ARTIFACT_PENDANT_OF_THE_LYRE,
		ARTIFACT_BEARHIDE_WRAPS, ARTIFACT_CUIRASS_OF_THE_STAG, ARTIFACT_WRAPS_OF_THE_OWL, ARTIFACT_VIKING_HATCHET
	},
	{
		{ ARTIFACT_SENTINELS_BRACER, ARTIFACT_SENTINELS_SHIELD },      // Haven
		{ ARTIFACT_SACRED_SEED, ARTIFACT_AVENGER_BOW },      // Preserve
		{ ARTIFACT_BOOK_OF_POWER, ARTIFACT_MAGISTERS_SANDALS },      // Academy
		{ ARTIFACT_RING_OF_BANISHMENT, ARTIFACT_ALTAR_OF_ELEMENTS_SHARD },      // Dungeon
		{ ARTIFACT_RING_OF_THE_UNREPENTANT, ARTIFACT_AMULET_OF_NECROMANCY },      // Necropolis
		{ ARTIFACT_HELM_OF_CHAOS, ARTIFACT_SHACKLES_OF_THE_LAST_MAN },      // Inferno
		{ ARTIFACT_RUNE_OF_FLAME },      // Fortress
		{ ARTIFACT_COLLAR_OF_PRIMAL_RAGE },      // Stronghold
	}
};

static void learnt(MapHero& hero, int) {
	give_pool_artifact(hero, "gear_up", pool);
}

static void weekly(MapHero& hero, events::Income& income) {
	if (!income.new_week || hero.skill(PERK_GEAR_UP) == 0) return;
	income.add(RESOURCE_GOLD, 400 * worn_artifacts_of_class(hero.hero, ARTIFACT_MINOR));
}

SKILL(GearUp) {
	events::on_skill(PERK_GEAR_UP, when::skill, learnt);
	events::on_income(when::skill, weekly);
}
