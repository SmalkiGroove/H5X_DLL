#include "pch.h"
#include "types/Creatures.h"
#include "artifacts/sets/DragonSet.h"
#include "combat/CombatFeedback.h"
#include <array>

// Dragon set (19), 4 pieces: the Legendary Dragon is summoned when any stack of creatures is killed; 6 pieces: when combat
// starts; 8 pieces: with 100% ATB. Once per side and combat.

Tunable<DragonCall> dragon_set_call;

static const int column_offset = 3;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Artfsets/9/Name.txt",
	L"{source} summons {target} ({value})." };

static PerCombat<std::array<bool, 2>> called;

static void call_dragon(Battle& battle, const HeroSide& own) {
	if (called.value[own.side]) return;
	called.value[own.side] = true;
	bool full_atb = own.hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 8;
	DragonCall call = dragon_set_call.apply(battle, own, { CREATURE_LEGENDARY_DRAGON, full_atb, false });
	if (call.done) return;
	combat_visual(battle, own.hero_unit, visual);
	ICombatUnit* dragon = summon_stack(battle, own, call.creature, 1, column_offset, log_line);
	if (dragon && call.full_atb) dragon->set_atb(atb_full);
}

static void at_combat_start(Battle& battle, const HeroSide& own) {
	if (own.hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 6) call_dragon(battle, own);
}

static void at_death(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (own.hero->artifact_set_count(ARTIFACT_SET_DRAGON) >= 4) call_dragon(battle, own);
}

ARTIFACT_SET(DragonSet) {
	events::on_combat_start(when::artifact + 30, at_combat_start);
	events::on_stack_death(when::artifact + 30, at_death);
}
