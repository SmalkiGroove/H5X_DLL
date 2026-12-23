#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Hangvul (Hangvul2, a specialization without ID). Governor of the Mines: Flame Lords and Thunder Thanes use their
// special ability on random enemy creatures when combat starts.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the ability is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Hangvul/Name.txt",
	L"{source} strikes at {target}." };

static int ability_of(int creature) {
	if (creature == CREATURE_WARLORD) return SPELL_ABILITY_FLAMESTRIKE;        // Flame Lord
	if (creature == CREATURE_THUNDER_THANE) return SPELL_ABILITY_STORMBOLT;
	return 0;
}

static void thanes_strike(Battle& battle, const HeroSide& own) {
	if (!is_hero_named(own.hero, "Hangvul2")) return;
	for (ICombatUnit* thane : creature_stacks(own.army, CREATURE_THANE)) {
		int ability = ability_of(creature_type(thane));
		if (!ability) continue;
		std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
		if (enemies.empty()) return;
		ICombatUnit* target = enemies[battle.random((int)enemies.size())];
		combat_log(battle, log_line, thane, target);
		combat_visual(battle, thane, visual);
		use_ability(battle, thane, ability, target);
	}
}

HERO(Hangvul) {
	events::on_combat_start(when::specialization + 10, thanes_strike);    // after the specializations that prepare a side
}
