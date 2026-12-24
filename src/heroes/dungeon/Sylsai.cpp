#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Sylsai. Corrupter: at the start of combat the hero casts Berserk on random enemy creatures, 1 + 1 every 20 hero
// levels, without mana. An enemy creature stack that dies is raised on the hero's side, with 10% + 1% per hero level of
// its starting size. No specialization ID in the hero data: Sylsai by name.

static const TriggerVisual berserk_visual = { nullptr, 0, nullptr };      // the spell is enough
static const TriggerVisual raise_visual = { nullptr, SPELL_ANIMATE_DEAD, nullptr };      // on the raised stack
static const TriggerLog berserk_line = { "/Text/Game/Heroes/Specializations/Dungeon/Sylsai/Name.txt",
	L"{target} is driven berserk." };
static const TriggerLog raise_line = { "/Text/Game/Heroes/Specializations/Dungeon/Sylsai/Name.txt",
	L"{source} raises {value} {target}." };

static const int appear_delay = 500;     // the raised stack shows this far into the Animate Dead effect (milliseconds)

static int raised;      // for the script names

static void corrupt(Battle& battle, const HeroSide& own) {
	if (!is_hero_named(own.hero, "Sylsai")) return;
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	int targets = 1 + own.hero->level() / 20;
	// In a random order until the game has accepted as many
	while (targets > 0 && !enemies.empty()) {
		int pick = battle.random((int)enemies.size());
		Battle start = battle;
		if (cast_free(battle, own.hero_unit, SPELL_BERSERK, enemies[pick])) {
			combat_log(start, berserk_line, own.hero_unit, enemies[pick]);
			combat_visual(start, own.hero_unit, berserk_visual);
			targets--;
		}
		enemies.erase(enemies.begin() + pick);
	}
}

static void raise(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() == own.army || !is_creature(dead) || !is_hero_named(own.hero, "Sylsai")) return;
	std::map<std::string, int>& army = combat_starting_army(1 - own.side);
	auto start = army.find(unit_name(battle.combat, dead));
	if (start == army.end()) return;      // not one of the stacks the enemy came with
	int amount = (start->second * (10 + own.hero->level()) + 99) / 100;
	int cell[4] = { 0 };
	dead->position(cell);
	int death_over = battle.start();
	ICombatUnit* stack = add_stack(battle, own.army, creature_type(dead), amount, cell[0], cell[1],
		"sylsai_raised_" + std::to_string(++raised), true, death_over + appear_delay);
	if (!stack) return;
	combat_log(battle, raise_line, own.hero_unit, stack, amount);
	combat_visual(battle, stack, raise_visual, death_over);
}

HERO(Sylsai) {
	events::on_combat_start(when::specialization, corrupt);
	events::on_stack_death(when::specialization, raise);
}
