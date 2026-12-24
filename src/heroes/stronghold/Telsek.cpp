#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Telsek. Fist of the Khan: Call of Blood on every Orc Warrior stack at the start of combat. (The attack and defense of the
// Orc Warriors and the Blood Rage are not combat effects of this file.)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the warcry is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Telsek/Name.txt",
	L"{source} stirs the Orcs' blood." };

static void call_of_blood(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_GRIM_FIGHTER)) return;
	std::vector<ICombatUnit*> orcs = creature_stacks(own.army, CREATURE_ORC_WARRIOR);
	if (orcs.empty()) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	for (ICombatUnit* stack : orcs) warcry(battle, own.hero_unit, SPELL_WARCRY_CALL_OF_BLOOD, stack);
}

HERO(Telsek) {
	events::on_combat_start(when::specialization, call_of_blood);
}
