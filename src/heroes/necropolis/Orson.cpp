#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Orson (Straker). Zombie Alpha: each turn of the hero, a pack of Zombies rises on a random cell, 1 + 1.5 per hero level
// and per turn taken by any unit since the hero's last one.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the new stack is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Necropolis/Orson/Name.txt",
	L"{value} {target} rise from the ground." };

static const int zombies[3] = { CREATURE_WALKING_DEAD, CREATURE_ZOMBIE, CREATURE_DISEASE_ZOMBIE };

struct Turns { int count; int last[2]; };      // unit turns so far, and at each side's last hero turn
static PerCombat<Turns> turns;
static int packs;                              // for the script names

static void count_turn(Battle& battle, ICombatUnit* unit) {
	turns.value.count++;
}

static void zombie_pack(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_ZOMBIES)) return;
	int since = turns.value.count - turns.value.last[own.side];
	turns.value.last[own.side] = turns.value.count;
	int amount = 1 + 3 * (own.hero->level() + since) / 2;
	int type = zombies[battle.random(3)];
	int width = 0, height = 0;
	battle.combat->grid_size(&width, &height);
	// two columns at each end and a row at each side are off the battlefield
	int x = 2 + battle.random(width - 4);
	int y = 1 + battle.random(height - 2);
	if (!nearest_free_cell(battle.combat, x, y)) return;
	ICombatUnit* stack = add_stack(battle, own.army, type, amount, x, y, "orson_zombies_" + std::to_string(++packs), true);
	if (!stack) return;
	combat_log(battle, log_line, own.hero_unit, stack, amount);
	combat_visual(battle, stack, visual);
}

HERO(Orson) {
	events::on_unit_turn(when::passive, count_turn);
	events::on_turn(when::specialization, zombie_pack);
}
