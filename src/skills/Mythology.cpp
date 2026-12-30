#include "pch.h"
#include "events/Events.h"
#include "skills/ArtifactGift.h"

// Mythology: a random relic of the faction set or a neutral set; each week 800 gold per relic worn, each day with the
// Cape of Kings

// The pool, from the mod's artifacts.lua: the neutral sets, then each faction set
static const ArtifactPool pool = {
	{
		ARTIFACT_CELESTIAL_JUSTICAR_SWORD, ARTIFACT_CELESTIAL_JUSTICAR_HELMET, ARTIFACT_MOONBLADE,
		ARTIFACT_CROWN_OF_THE_FROST_LORD, ARTIFACT_CODEX_OF_THE_SAINT, ARTIFACT_CELESTIAL_JUSTICAR_SHIELD,
		ARTIFACT_SPEAR_OF_THE_FROST_LORD, ARTIFACT_ELRATHS_UNITY, ARTIFACT_MOONLIGHT_BAND, ARTIFACT_MOON_CHARM,
		ARTIFACT_MOONLIGHT_COAT, ARTIFACT_CELESTIAL_JUSTICAR_ARMOR
	},
	{
		{ ARTIFACT_SENTINELS_BREASTPLATE, ARTIFACT_SENTINELS_BLADE },      // Haven
		{ ARTIFACT_PLUMED_BOOTS, ARTIFACT_SYLVAN_AMULET },      // Preserve
		{ ARTIFACT_ROBE_OF_THE_MAGISTER },      // Academy
		{ ARTIFACT_CLOAK_OF_DARKNESS },      // Dungeon
		{ ARTIFACT_STAFF_OF_THE_NETHERWORLD, ARTIFACT_CLOAK_OF_DEATHS_SHADOW },      // Necropolis
		{ ARTIFACT_OBSIDIAN_ARMOR, ARTIFACT_WILL_OF_URGASH },      // Inferno
		{ ARTIFACT_AXE_OF_THE_MOUNTAIN_LORDS },      // Fortress
		{ ARTIFACT_OGRE_CLUB, ARTIFACT_OGRE_SHIELD },      // Stronghold
	}
};

static void learnt(MapHero& hero, int) {
	give_pool_artifact(hero, "mythology", pool);
}

static void weekly(MapHero& hero, events::Income& income) {
	if (!(income.new_week || hero.hero->has_artifact(ARTIFACT_CAPE_OF_KINGS)) || hero.skill(PERK_MYTHOLOGY) == 0) return;
	income.add(RESOURCE_GOLD, 800 * worn_artifacts_of_class(hero.hero, ARTIFACT_RELIC));
}

SKILL(Mythology) {
	events::on_skill(PERK_MYTHOLOGY, when::skill, learnt);
	events::on_income(when::skill, weekly);
}
