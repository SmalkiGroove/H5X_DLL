#include "pch.h"
#include "types/Abilities.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Shadya (Kelodin). Witch Queen: at the start of combat, the hero casts Slow on a random enemy melee creature and
// Confusion on a random enemy ranged creature, without mana. No specialization ID in the hero data: Kelodin by name.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spells are enough
static const TriggerLog slow_line = { "/Text/Game/Heroes/Specializations/Dungeon/Shadya/Name.txt",
	L"{source} slows {target}." };
static const TriggerLog confusion_line = { "/Text/Game/Heroes/Specializations/Dungeon/Shadya/Name.txt",
	L"{source} confuses {target}." };

// On the enemy shooters or on the others, in a random order until the game accepts one
static void curse_one(Battle& battle, const HeroSide& own, int spell, bool shooters, const TriggerLog& log) {
	std::vector<ICombatUnit*> targets;
	for (ICombatUnit* enemy : creature_stacks(battle.combat->army(1 - own.side))) {
		if (enemy->has_ability(ABILITY_SHOOTER) == shooters) targets.push_back(enemy);
	}
	while (!targets.empty()) {
		int pick = battle.random((int)targets.size());
		Battle start = battle;
		if (cast_free(battle, own.hero_unit, spell, targets[pick])) {
			combat_log(start, log, own.hero_unit, targets[pick]);
			combat_visual(start, own.hero_unit, visual);
			return;
		}
		targets.erase(targets.begin() + pick);
	}
}

static void witchcraft(Battle& battle, const HeroSide& own) {
	if (!is_hero_named(own.hero, "Kelodin")) return;
	curse_one(battle, own, SPELL_SLOW, false, slow_line);
	curse_one(battle, own, SPELL_FORGETFULNESS, true, confusion_line);
}

HERO(Shadya) {
	events::on_combat_start(when::specialization, witchcraft);
}
