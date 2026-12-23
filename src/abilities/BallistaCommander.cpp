#include "pch.h"
#include "types/Abilities.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// ABILITY_BALLISTA_COMMANDER (id 146, named ABILITY_AURA_OF_FIRE_VULNERABILITY in the mod's types.xml; the Marksman):
// when positioned directly in front of the ballista (column x = 2 + 13 * side, rows 5 and 6), the creature transfers its
// own ATB to it at the start of its turn: the ballista gets 100% ATB, and the creature loses 100% ATB minus 10% per base
// weekly growth in the stack. No effect with less than one weekly growth. At every such turn.

static const int column_attacker = 2;
static const int column_step = 13;                // defender column = attacker column + 13
static const float max_commander_atb = 0.999f;    // just behind the ballista
static const float atb_per_growth = 10.0f;

static const TriggerVisual visual = { "/Text/Game/Scripts/Combat/BallistaCommander.txt", 0, "happy" };
static const TriggerLog log_line = { "/Text/Game/Creatures/Creature_abilities/Aura_of_fire_vulnerability/name.txt",
	L"The ballista takes over the turn of {source}." };

static void transfer_atb(Battle& battle, ICombatUnit* unit) {
	if (!is_creature(unit) || !((ICombatCreature*)unit)->has_ability(ABILITY_BALLISTA_COMMANDER)) return;
	ICombatUnit* ballista = side_ballista(unit->side());
	if (!ballista || ballista->is_dead()) return;
	int side = side_of(battle.combat, unit->side());
	int position[4] = { 0 };
	unit->position(position);
	if ((position[1] != 5 && position[1] != 6) || position[0] != column_attacker + side * column_step) return;

	float growths = ((ICombatCreature*)unit)->growth_ratio();
	if (growths < 1.0f) return;

	float atb = growths / atb_per_growth;
	writeLog(INFO, "BallistaCommander: activated, growth ratio " + std::to_string(growths));
	combat_log(battle, log_line, unit);
	combat_visual(battle, unit, visual);
	ballista->set_atb(atb_full);
	unit->set_atb(atb < max_commander_atb ? atb : max_commander_atb);
}

ABILITY(BallistaCommander) {
	events::on_unit_turn(when::passive, transfer_atb);
}
