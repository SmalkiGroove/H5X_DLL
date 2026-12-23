#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Bestial set (29), 4 pieces: a random beast is called at the start of combats, (((10 - tier) ^ 3 + tier) / 2) of them.

static const int beasts[] = { CREATURE_GRIFFIN, CREATURE_UNICORN, CREATURE_WYVERN, CREATURE_HYDRA, CREATURE_NIGHTMARE,
	CREATURE_WOLF, CREATURE_MANTICORE, CREATURE_SNOW_APE, CREATURE_CAVE_SPIDER, CREATURE_BASILISK };
static const int column_offset = 4;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Artfsets/19/Name.txt",
	L"{source} summons {target} ({value})." };

static void call_beast(Battle& battle, const HeroSide& own) {
	if (own.hero->artifact_set_count(ARTIFACT_SET_BESTIAL) < 4) return;
	int beast = beasts[battle.random(sizeof(beasts) / sizeof(beasts[0]))];
	int tier = get_creature_data(beast)[0x8C / 4];
	int weak = 10 - tier;
	combat_visual(battle, own.hero_unit, visual);
	summon_stack(battle, own, beast, (weak * weak * weak + tier) / 2, column_offset, log_line);
}

ARTIFACT_SET(BestialSet) {
	events::on_combat_start(when::artifact + 20, call_beast);
}
