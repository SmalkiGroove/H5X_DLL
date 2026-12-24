#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "events/Stats.h"
#include "combat/CombatFeedback.h"

// Eruina. Coven Mistress: on each turn of the hero, 20% + 2% per hero level that a Shadow Witch stack refills its mana;
// enemy creatures have -1 luck. (The shot at the hero's spell target is the game's own specialization.)

static const TriggerVisual visual = { nullptr, SPELL_SPIRIT_LINK, nullptr };      // on who gets the mana
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Dungeon/Eruina/Name.txt",
	L"{target} refills its mana." };

static void refill_witches(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_MATRON_SALVO)) return;
	int chance = 20 + 2 * own.hero->level();
	for (ICombatUnit* witches : creature_stacks(own.army, CREATURE_MATRON)) {
		if (witches->current_mana() >= witches->max_mana() || battle.random(100) >= chance) continue;
		combat_log(battle, log_line, own.hero_unit, witches);
		combat_visual(battle, witches, visual);
		witches->set_current_mana(witches->max_mana());
	}
}

static void lower_luck(EnemyStat& stat) {
	if (stat.enemy->has_spec(HERO_SPEC_MATRON_SALVO)) stat.value -= 1;
}

HERO(Eruina) {
	events::on_turn(when::specialization, refill_witches);
	stats::creature_luck.add(step::flat, lower_luck);
}
