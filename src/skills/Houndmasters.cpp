#include "pch.h"
#include "types/Creatures.h"
#include "skills/Houndmasters.h"
#include "combat/CombatFeedback.h"

// (185) Houndmasters: a stack of Wolves joins the army for the combat, 10 plus 2 to 3 times the hero level of them.

Tunable<HoundPack> houndmasters_pack;

static const int base_count = 10;
static const int count_per_level = 2;
static const int column_offset = 1;     // column from the hero's end of the battlefield

static const TriggerVisual visual = { nullptr, 0, nullptr };          // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Skills/Common/WarMachines/Houndmasters/Name.txt",
	L"{source} summons {target} ({value})." };

static void summon_hounds(Battle& battle, const HeroSide& own) {
	int level = own.hero->level();
	if (own.hero->skill_mastery(PERK_HOUNDMASTERS) < 1 || level < 1) return;
	// between 2 and 3 times the level
	HoundPack pack = { CREATURE_WOLF, base_count + count_per_level * level + battle.random(level + 1), 1 };
	pack = houndmasters_pack.apply(battle, own, pack);
	for (int i = 0; i < pack.stacks; i++) {
		ICombatUnit* stack = summon_stack(battle, own, pack.creature, pack.count, column_offset, log_line);
		if (stack) combat_visual(battle, stack, visual);
	}
}

SKILL(Houndmasters) {
	events::on_combat_start(when::skill + 10, summon_hounds);
}
