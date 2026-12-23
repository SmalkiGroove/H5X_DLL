#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Nur. Mystic: at the start of combat, Arcane Crystals appear near random enemy stacks, one per 8 mana the hero has,
// each for 1 mana. (The mana restored in combat is the game's own specialization.)

static const int mana_per_crystal = 8;
static const int reach = 2;          // cells around the enemy the crystal is thrown at
static const int delay = 150;        // between two crystals, on the combat timeline (ms)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the crystals are enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Academy/Nur/Name.txt",
	L"{source} summons {value} Arcane Crystals." };

static int clamp(int value, int low, int high) {
	return value < low ? low : value > high ? high : value;
}

static void arcane_crystals(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_INEXHAUSTIBLE)) return;
	int mana = own.hero_unit->current_mana();
	int crystals = mana / mana_per_crystal;
	if (crystals <= 0 || creature_stacks(battle.combat->army(1 - own.side)).empty()) return;
	int width = 0, height = 0;
	battle.combat->grid_size(&width, &height);
	combat_log(battle, log_line, own.hero_unit, nullptr, crystals);
	combat_visual(battle, own.hero_unit, visual);
	int first = battle.start();
	int summoned = 0;
	for (int i = 0; i < crystals; i++) {
		std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
		if (enemies.empty()) break;
		int cell[4] = { 0 };
		enemies[battle.random((int)enemies.size())]->position(cell);
		// two columns at each end and a row at each side are off the battlefield
		int x = clamp(cell[0] + battle.random(2 * reach + 1) - reach, 2, width - 3);
		int y = clamp(cell[1] + battle.random(2 * reach + 1) - reach, 1, height - 2);
		if (!nearest_free_cell(battle.combat, x, y)) break;
		if (cast_free_at(battle, own.hero_unit, SPELL_ARCANE_CRYSTAL, x, y, first + summoned * delay)) summoned++;
	}
	own.hero_unit->set_current_mana(mana - summoned);
}

HERO(Nur) {
	events::on_combat_start(when::specialization, arcane_crystals);
}
