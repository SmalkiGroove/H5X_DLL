#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroClasses.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"

// Leadership: after defeating a neutral army, 10 / 15 / 20% of the defeated troops join the hero's side in a caravan.
// Charisma doubles it. Duncan (Demagogue): +1% per hero level. Arantir (Death Lord): +50% of the defeated undead.
// Bearhide Wraps: +10%. Herald of Death: the joiners are undead creatures of their level.

static bool is_undead(int creature) {
	return creature_faction(creature) == TOWN_NECROPOLIS || creature == CREATURE_MUMMY
		|| creature == CREATURE_BONE_DRAGON || creature == CREATURE_SHADOW_DRAGON || creature == CREATURE_HORROR_DRAGON;
}

static int to_undead(int creature) {
	static const int by_tier[] = { CREATURE_SKELETON, CREATURE_WALKING_DEAD, CREATURE_MANES, CREATURE_VAMPIRE,
		CREATURE_LICH, CREATURE_WIGHT, CREATURE_BONE_DRAGON };
	int tier = creature_tier(creature);
	return is_undead(creature) || tier < 1 || tier > 7 ? creature : by_tier[tier - 1];
}

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	int mastery = hero.skill(SKILL_LEADERSHIP);
	if (!combat.won || mastery == 0 || !combat.enemy.neutral()) return;

	int rate = 5 + 5 * mastery;
	int bonus = 0;
	if (hero.skill(PERK_CHARISMA) > 0) bonus += rate;
	if (hero.hero->has_spec(HERO_SPEC_COURTIER) && hero.hero->hero_class() == HERO_CLASS_HAVEN_MIGHT)
		bonus += hero.level();                                             // Duncan
	if (hero.hero->has_artifact(ARTIFACT_BEARHIDE_WRAPS)) bonus += 10;
	bool death_lord = hero.hero->has_spec(HERO_SPEC_COURTIER)
		&& hero.hero->hero_class() == HERO_CLASS_NECROPOLIS_MIGHT;          // Arantir
	bool herald = hero.skill(PERK_HERALD_OF_DEATH) > 0;

	std::vector<CreatureGroup> joiners;
	for (const CombatResultStack& stack : combat.enemy) {
		int percent = rate + bonus + (death_lord && is_undead(stack.creature) ? 50 : 0);
		int amount = stack.count * percent / 100;
		if (amount > 0) joiners.push_back({ herald ? to_undead(stack.creature) : stack.creature, amount });
	}
	hero.send_caravan(joiners);
}

SKILL(Leadership) {
	events::on_after_combat(when::skill, after_combat);
}
