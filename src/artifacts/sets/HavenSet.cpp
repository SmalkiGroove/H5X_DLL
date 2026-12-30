#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Haven set (11), 4 pieces, Haven hero: the Angels of the army Encourage a random ally each turn (free, the turn is kept).
// Any hero: after a victory, +1 Attack and Defense until the next battle for each 1000 of the defeated army's value.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the cast is enough, nothing is added
static const TriggerLog log_line = { "/Text/Game/Artfsets/1/Name.txt",
	L"Free Encourage from {source}." };

// The Angel whose turn starts casts Encourage on a random ally
static void encourage(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!is_creature(unit) || creature_family(unit) != CREATURE_ANGEL) return;
	if (own.hero->artifact_set_count(ARTIFACT_SET_HAVEN) < 4 || !is_haven(own.hero)) return;

	std::vector<ICombatUnit*> allies;
	for (ICombatUnit* ally : creature_stacks(own.army)) {
		if (ally != unit) allies.push_back(ally);
	}
	// In a random order until the game accepts one (some creatures cannot be encouraged)
	while (!allies.empty()) {
		int pick = battle.random((int)allies.size());
		Battle start = battle;
		if (cast_free(battle, unit, SPELL_ENCOURAGE, allies[pick])) {
			combat_log(start, log_line, unit);
			combat_visual(start, own.hero_unit, visual);
			return;
		}
		allies.erase(allies.begin() + pick);
	}
}

static void trophies(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.hero->artifact_set_count(ARTIFACT_SET_HAVEN) < 4) return;
	int bonus = losses_value(combat.enemy) / 1000;
	if (bonus <= 0) return;
	hero.give_battle_bonus(BONUS_ATTACK, bonus);
	hero.give_battle_bonus(BONUS_DEFENSE, bonus);
}

ARTIFACT_SET(HavenSet) {
	events::on_turn(when::artifact, encourage);
	events::on_after_combat(when::artifact, trophies);
}
