#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Boss1. Father of Dragons: on each turn of the hero, a benediction on all the dragon stacks of the army, without mana, a
// random one among those not cast yet (all of them again once each has been). No specialization ID in the hero data:
// by name.

static const int benedictions[] = { SPELL_BLESS, SPELL_HASTE, SPELL_STONESKIN, SPELL_BLOODLUST, SPELL_DEFLECT_ARROWS,
	SPELL_CELESTIAL_SHIELD, SPELL_REGENERATION };
static const int dragons[] = { CREATURE_BONE_DRAGON, CREATURE_GREEN_DRAGON, CREATURE_DEEP_DRAGON, CREATURE_FIRE_DRAGON,
	CREATURE_LEGENDARY_DRAGON };
static const int cast_spacing = 150;      // between two casts, so that they overlap (milliseconds)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spells are enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Neutral/KhaBeleth/Name.txt",
	L"{source} blesses the dragons." };

static PerCombat<std::vector<int>> left;        // benedictions not cast yet

static void bless_dragons(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !is_hero_named(own.hero, "Boss1")) return;
	std::vector<ICombatUnit*> stacks;
	for (int family : dragons) {
		for (ICombatUnit* stack : creature_stacks(own.army, family)) stacks.push_back(stack);
	}
	if (stacks.empty()) return;
	if (left.value.empty()) left.value.assign(std::begin(benedictions), std::end(benedictions));
	int index = battle.random((int)left.value.size());
	int spell = left.value[index];
	left.value.erase(left.value.begin() + index);
	combat_log(battle, log_line, unit);
	combat_visual(battle, unit, visual);
	int time = battle.start();
	for (ICombatUnit* stack : stacks) {
		if (cast_free(battle, unit, spell, stack, time)) time += cast_spacing;
	}
}

HERO(Boss1) {
	events::on_turn(when::specialization, bless_dragons);
}
