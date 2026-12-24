#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Deleb. Volcanic: at the start of combat, Land Mines around each enemy creature; on each turn of the hero, packs of Earth
// Elementals on random cells, 3 + 1 every 10 hero levels, of 1 + 1 every 3 hero levels each, as long as fewer than 11
// are on the field. No specialization ID in the hero data: Deleb by name.

static const int max_stacks = 11;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spells and the new stacks are enough
static const TriggerLog mines_line = { "/Text/Game/Heroes/Specializations/Inferno/Deleb/Name.txt",
	L"{source} mines the ground under the enemy." };
static const TriggerLog elementals_line = { "/Text/Game/Heroes/Specializations/Inferno/Deleb/Name.txt",
	L"{source} calls {value} packs of Earth Elementals." };

static int packs;                              // for the script names

static void minefields(Battle& battle, const HeroSide& own) {
	if (!is_hero_named(own.hero, "Deleb")) return;
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (enemies.empty()) return;
	combat_log(battle, mines_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	// centred on the stack itself: the mines take the free cells around it
	for (ICombatUnit* enemy : enemies) {
		int cell[4] = { 0 };
		enemy->position(cell);
		cast_free_over(battle, own.hero_unit, SPELL_LAND_MINE, cell[0], cell[1]);
	}
}

static void elementals(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !is_hero_named(own.hero, "Deleb")) return;
	int standing = 0;
	for (ICombatUnit* stack : creature_stacks(own.army)) {
		if (creature_type(stack) == CREATURE_EARTH_ELEMENTAL) standing++;
	}
	if (standing >= max_stacks) return;
	int count = 3 + own.hero->level() / 10;
	int amount = 1 + own.hero->level() / 3;
	int width = 0, height = 0;
	battle.combat->grid_size(&width, &height);
	combat_log(battle, elementals_line, unit, nullptr, count);
	combat_visual(battle, unit, visual);
	for (int stack = 0; stack < count; stack++) {
		// two columns at each end and a row at each side are off the battlefield
		int x = 2 + battle.random(width - 4);
		int y = 1 + battle.random(height - 2);
		if (!nearest_free_cell(battle.combat, x, y)) return;
		add_stack(battle, own.army, CREATURE_EARTH_ELEMENTAL, amount, x, y, "deleb_elementals_" + std::to_string(++packs),
			true);
	}
}

HERO(Deleb) {
	events::on_combat_start(when::specialization, minefields);
	events::on_turn(when::specialization, elementals);
}
