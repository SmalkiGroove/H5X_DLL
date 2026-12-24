#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "events/Stats.h"
#include "combat/CombatFeedback.h"

// Sovereign. Specialization: at the start of combat, every Inferno creature of the army gates to a random cell; enemy
// creatures have -1 morale. (The weekly growth is not a combat effect.)

static const int gating_delay = 200;      // between two gatings, so that they overlap (milliseconds)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the gating is enough
static const TriggerLog gate_line = { "/Text/Game/Heroes/Specializations/Inferno/Sovereign/Name.txt",
	L"{source} opens the gates." };

static void mass_gating(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_DEMON_HUNTER)) return;
	int width = 0, height = 0;
	battle.combat->grid_size(&width, &height);
	combat_log(battle, gate_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	int time = battle.start();
	for (ICombatUnit* unit : creature_stacks(own.army)) {
		if (creature_town(unit) != TOWN_INFERNO) continue;
		// the cells the game accepts for this creature (its size, its range)
		std::vector<std::pair<int, int>> cells;
		for (int x = 2; x <= width - 3; x++) {
			for (int y = 1; y <= height - 2; y++) {
				if (ability_fits(unit, SPELL_ABILITY_GATING, x, y)) cells.push_back({ x, y });
			}
		}
		if (cells.empty()) continue;
		const std::pair<int, int>& cell = cells[battle.random((int)cells.size())];
		use_ability_at(battle, unit, SPELL_ABILITY_GATING, cell.first, cell.second, time);
		time += gating_delay;
	}
}

static void lower_morale(EnemyStat& stat) {
	if (stat.enemy->has_spec(HERO_SPEC_DEMON_HUNTER)) stat.value -= 1;
}

HERO(Sovereign) {
	stats::creature_morale.add(step::flat, lower_morale);
	events::on_combat_start(when::specialization, mass_gating);
}
