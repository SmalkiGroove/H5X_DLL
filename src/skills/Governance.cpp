#include "pch.h"
#include "types/HeroClasses.h"
#include "events/Events.h"

// Governance: at the start of each week 1000 / 2500 / 5000 gold and 1 / 2 / 3 of the resource of the faction's silo
// (Cape of Kings: 1000 gold and 1 resource more). The town conversion ability is still in the mod's script.

static Resource silo_resource(IHero* hero) {
	switch (hero->hero_class()) {
	case HERO_CLASS_HAVEN_MIGHT: case HERO_CLASS_HAVEN_MAGIC:
	case HERO_CLASS_FORTRESS_MIGHT: case HERO_CLASS_FORTRESS_MAGIC:
		return RESOURCE_CRYSTAL;
	case HERO_CLASS_PRESERVE_MIGHT: case HERO_CLASS_PRESERVE_MAGIC:
	case HERO_CLASS_ACADEMY_MIGHT: case HERO_CLASS_ACADEMY_MAGIC:
		return RESOURCE_GEM;
	case HERO_CLASS_DUNGEON_MIGHT: case HERO_CLASS_DUNGEON_MAGIC:
	case HERO_CLASS_INFERNO_MIGHT: case HERO_CLASS_INFERNO_MAGIC:
		return RESOURCE_SULFUR;
	case HERO_CLASS_BATTLE_COMMANDER: {      // Darkstorm (Dungeon) and Tazar (Fortress)
		const char** name = hero->script_name();
		return std::string(name[0], name[1]) == "Darkstorm" ? RESOURCE_SULFUR : RESOURCE_CRYSTAL;
	}
	default:                                  // Necropolis, Stronghold
		return RESOURCE_MERCURY;
	}
}

static void weekly(MapHero& hero, events::Income& income) {
	if (!income.new_week) return;
	static const int gold[] = { 0, 1000, 2500, 5000 };
	int mastery = hero.skill(SKILL_GOVERNANCE);
	if (mastery == 0) return;
	if (mastery > 3) mastery = 3;
	int bonus = hero.hero->has_artifact(ARTIFACT_CAPE_OF_KINGS) ? 1 : 0;
	income.add(RESOURCE_GOLD, gold[mastery] + 1000 * bonus);
	income.add(silo_resource(hero.hero), mastery + bonus);
}

SKILL(Governance) {
	events::on_income(when::skill, weekly);
}
