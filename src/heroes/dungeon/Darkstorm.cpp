#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Darkstorm. Minotaur General: Darkstorm fights on the battlefield, as the creature of the hero's level. If he falls,
// the combat is lost whatever troops remain.

static const int highest_level = 50;       // CREATURE_DARKSTORM_50

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the new unit is enough
static const TriggerLog arrival_line = { "/Text/Game/Heroes/Specializations/Dungeon/Darkstorm/Name.txt",
	L"{source} takes the field." };
static const TriggerLog fall_line = { "/Text/Game/Heroes/Specializations/Dungeon/Darkstorm/Name.txt",
	L"{target} has fallen: the battle is lost." };

struct Champions { ICombatUnit* side[2]; };      // Darkstorm on the battlefield
static PerCombat<Champions> champions;

static void take_the_field(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_MINOTAURS)) return;
	int level = own.hero->level();
	if (level < 1) level = 1;
	if (level > highest_level) level = highest_level;
	combat_log(battle, arrival_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	// not summoned: the side lives as long as he does, and the army does not keep a unit that is not one of its stacks
	champions.value.side[own.side] = add_stack_at_side(battle, own.side, CREATURE_DARKSTORM_1 + level - 1, 1, 1, false);
}

// The side has no unit left to fight with: the game's end of combat check gives the victory to the other one
static void fall(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead != champions.value.side[own.side]) return;
	champions.value.side[own.side] = nullptr;
	combat_log(battle, fall_line, own.hero_unit, dead);
	std::vector<ICombatUnit*> units;
	SideUnits side(own.army);
	for (int i = 0; i < side.size(); i++) {
		ICombatUnit* unit = side[i];
		if (unit && unit != dead && unit->combat_stack() && !unit->is_dead()) units.push_back(unit);
	}
	for (ICombatUnit* unit : units) remove_unit(unit);
}

HERO(Darkstorm) {
	events::on_combat_start(when::specialization, take_the_field);
	events::on_stack_death(when::specialization, fall);
}
