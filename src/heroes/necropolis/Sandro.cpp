#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Sandro. Great Lich: an enemy creature stack that dies is raised on the hero's side as its undead equivalent, with
// 10% + 1% per hero level of its starting size. No specialization ID in the hero data: Sandro by name.

static const TriggerVisual raise_visual = { nullptr, SPELL_ANIMATE_DEAD, nullptr };      // on the raised stack
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Necropolis/Sandro/Name.txt",
	L"{source} raises {value} {target}." };

static int raised;      // for the script names

// An undead stays itself; any other creature gives the Necropolis base creature of its tier
static int undead_of(ICombatUnit* unit) {
	static const int of_tier[7] = { CREATURE_SKELETON, CREATURE_WALKING_DEAD, CREATURE_MANES, CREATURE_VAMPIRE,
		CREATURE_LICH, CREATURE_BLACK_KNIGHT, CREATURE_WIGHT };
	int type = creature_type(unit);
	if (creature_town(unit) == TOWN_NECROPOLIS || type == CREATURE_MUMMY) return type;
	int tier = combat_stack_of(unit)->tier();
	return of_tier[tier < 1 ? 0 : tier > 7 ? 6 : tier - 1];
}

static void raise(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() == own.army || !is_creature(dead) || !is_hero_named(own.hero, "Sandro")) return;
	std::map<std::string, int>& army = combat_starting_army(1 - own.side);
	auto start = army.find(unit_name(battle.combat, dead));
	if (start == army.end()) return;      // not one of the stacks the enemy came with
	int amount = (start->second * (10 + own.hero->level()) + 99) / 100;
	raise_stack(battle, own, dead, undead_of(dead), amount, "sandro_raised_" + std::to_string(++raised), raise_visual,
		log_line);
}

HERO(Sandro) {
	events::on_stack_death(when::specialization, raise);
}
