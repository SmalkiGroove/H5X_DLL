#include "pch.h"
#include "events/Events.h"
#include "skills/ArtifactGift.h"

// Heroes' Legacy: a random major artifact of the faction set or a neutral set; each week 600 gold per major artifact worn

// The pool, from the mod's artifacts.lua: the neutral sets, then each faction set
static const ArtifactPool pool = {
	{
		ARTIFACT_WAR_DRUMS, ARTIFACT_NECKLACE_OF_VICTORY, ARTIFACT_WAR_BANNER, ARTIFACT_BOOTS_OF_INTERFERENCE,
		ARTIFACT_TURBAN_OF_ENLIGHTMENT, ARTIFACT_SCALE_MAIL_OF_ENLIGHTMENT, ARTIFACT_WAR_HORN,
		ARTIFACT_PENDANT_OF_CONFLUX, ARTIFACT_SANDALS_OF_THE_BLESSED, ARTIFACT_RUNIC_WAR_AXE,
		ARTIFACT_RUNIC_WAR_HARNESS, ARTIFACT_ELDENAS_CIRCLET, ARTIFACT_CLOAK_OF_THE_SAINT, ARTIFACT_GENJIS_HAT,
		ARTIFACT_GENJIS_VEST, ARTIFACT_GENJIS_SANDALS, ARTIFACT_GENJIS_SILKSWORD, ARTIFACT_STAFF_OF_THE_SAINT,
		ARTIFACT_SKULL_MASK, ARTIFACT_DEADWOOD_STAFF, ARTIFACT_HELM_OF_THE_WARMAGE, ARTIFACT_SPIRIT_OF_OPPRESSION
	},
	{
		{ ARTIFACT_SENTINELS_HELM, ARTIFACT_SENTINELS_BOOTS },      // Haven
		{ ARTIFACT_RANGERS_CUIRASS, ARTIFACT_RANGERS_CAPE },      // Preserve
		{ ARTIFACT_STAFF_OF_THE_MAGISTER, ARTIFACT_CROWN_OF_THE_MAGISTER, ARTIFACT_RING_OF_THE_MAGISTER },      // Academy
		{ ARTIFACT_SHADOW_MASK, ARTIFACT_SHADOW_BLADE, ARTIFACT_SHADOWSTEP_SHOES },      // Dungeon
		{ ARTIFACT_HELM_OF_THE_LICH, ARTIFACT_DEATH_KNIGHT_BOOTS },      // Necropolis
		{ ARTIFACT_RING_OF_THE_BROKEN_WILL, ARTIFACT_RING_OF_THE_SHADOWBRAND },      // Inferno
		{ ARTIFACT_HELM_OF_THE_DWARVEN_KINGS, ARTIFACT_CUIRASS_OF_THE_DWARVEN_KINGS, ARTIFACT_GREAVES_OF_THE_DWARVEN_KINGS, ARTIFACT_SHIELD_OF_THE_DWARVEN_KINGS },      // Fortress
		{ ARTIFACT_BARBARIAN_HELMET, ARTIFACT_BARBARIAN_CAPE, ARTIFACT_BARBARIAN_CUIRASS },      // Stronghold
	}
};

static void learnt(MapHero& hero, int) {
	give_pool_artifact(hero, "heroes_legacy", pool);
}

static void weekly(MapHero& hero, events::Income& income) {
	if (!income.new_week || hero.skill(PERK_HEROES_LEGACY) == 0) return;
	income.add(RESOURCE_GOLD, 600 * worn_artifacts_of_class(hero.hero, ARTIFACT_MAJOR));
}

SKILL(HeroesLegacy) {
	events::on_skill(PERK_HEROES_LEGACY, when::skill, learnt);
	events::on_income(when::skill, weekly);
}
