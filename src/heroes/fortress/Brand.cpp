#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Brand. Flamboyant: summons a line of Fire Wall when combat starts, without mana, over the obstacles in its way.
// Agrael has the same specialization: told apart by the class.

static const int wall_column[2] = { 12, 5 };       // by side: in front of the enemy
static const int wall_rows[] = { 3, 6, 9 };        // the middle of each wall (3 tiles high): a line from row 2 to 10

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the walls are enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Brand/Name.txt",
	L"{source} raises a line of fire." };

static void fire_line(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_WEILDER_OF_FIRE) || !is_fortress(own.hero)) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	for (int row : wall_rows) cast_free_over(battle, own.hero_unit, SPELL_FIREWALL, wall_column[own.side], row);
}

HERO(Brand) {
	events::on_combat_start(when::specialization, fire_line);
}
