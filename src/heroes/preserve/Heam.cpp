#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Heam (Findan). Master of Archery: the largest stack of Hunters in the hero's army shoots a random enemy when combat
// starts.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the shot is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Preserve/Findan/Name.txt",
	L"{source} shoots at {target}." };

static void opening_shot(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_ELVES)) return;
	ICombatUnit* hunters = nullptr;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_WOOD_ELF)) {
		if (!hunters || unit->count() > hunters->count()) hunters = unit;
	}
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (!hunters || enemies.empty()) return;
	ICombatUnit* target = enemies[battle.random((int)enemies.size())];
	combat_log(battle, log_line, hunters, target);
	combat_visual(battle, hunters, visual);
	shoot(battle, hunters, target);
}

HERO(Heam) {
	events::on_combat_start(when::specialization, opening_shot);
}
