#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Ornella. Frost Mage: each turn of the hero, they cast Ice Bolt on a random enemy creature, paying its mana and keeping
// the turn. No specialization ID in the hero data: OrnellaNecro by name.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Necropolis/Ornella/Name.txt",
	L"{source} throws an Ice Bolt at {target}." };

static void frost(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !is_hero_named(own.hero, "OrnellaNecro")) return;
	int cost = spell_cost(unit, SPELL_ICE_BOLT);
	int mana = unit->current_mana();
	if (mana < cost) return;
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	// In a random order until the game accepts one
	while (!enemies.empty()) {
		int pick = battle.random((int)enemies.size());
		Battle start = battle;
		if (cast_free(battle, unit, SPELL_ICE_BOLT, enemies[pick])) {
			combat_log(start, log_line, unit, enemies[pick]);
			combat_visual(start, unit, visual);
			unit->set_current_mana(mana - cost);
			return;
		}
		enemies.erase(enemies.begin() + pick);
	}
}

HERO(Ornella) {
	events::on_turn(when::specialization, frost);
}
