#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"
#include "events/Stats.h"

// Battle Commander: +2 Attack and Defense, +1 morale, and 19 + the week number War Dancers join at the start of each week
// (the Attack and the War Dancers that join on learning are the game's own grant)

static void raise_defense(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_BATTLE_COMMANDER) > 0) stat.value += 2;
}
static void raise_morale(HeroStat& stat) {
	if (stat.hero->skill_mastery(PERK_BATTLE_COMMANDER) > 0) stat.value += 1;
}

static void weekly(MapHero& hero) {
	if (hero.skill(PERK_BATTLE_COMMANDER) > 0) hero.add_creatures(CREATURE_WAR_DANCER, 19 + hero.week());
}

SKILL(BattleCommander) {
	events::on_new_week(when::skill, weekly);
	stats::primary_defense.add(step::flat, raise_defense);
	stats::hero_morale.add(step::flat, raise_morale);
}
