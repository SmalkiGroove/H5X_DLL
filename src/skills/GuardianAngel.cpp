#include "pch.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (78) Guardian Angel: when the enemy has no unit left, an Archangel appears, resurrects the stack of the starting army with
// the most valuable losses (creatures lost * 2 ^ tier), and disappears. The defeat case is handled by the game, and the
// victory reuses its effect (play_guardian_angel), with the stack chosen here: the game's own choice only takes dead stacks.

// The test of that effect for a dead stack (ecx = CCombat, edx = unit): it can come back where it lies
typedef char(__fastcall* CanResurrectDeadFn)(ICombat* combat, ICombatUnit* unit);
static const CanResurrectDeadFn can_resurrect_dead = (CanResurrectDeadFn)0x00977DA0;

static const TriggerLog log_line = { "/Text/Game/Skills/Unique/Courage/GuardianAngel/Name.txt",
	L"An Archangel resurrects {target}." };

// The winning side, when its hero has Guardian Angel and the other side has no unit left; -1 otherwise.
static int angel_side(ICombat* combat) {
	if (!combat->army(0) || !combat->army(1)) return -1;
	bool out[2] = { combat->army(0)->has_no_units(), combat->army(1)->has_no_units() };
	if (out[0] == out[1]) return -1;
	int side = out[0] ? 1 : 0;
	IHero* hero = side_hero(combat->army(side));
	if (!hero || hero->skill_mastery(PERK_GUARDIAN_ANGEL) < 1) return -1;
	// the other side's own Angel is still to come: not a victory yet
	ICombatArmy* enemy = combat->army(1 - side);
	IHero* enemy_hero = side_hero(enemy);
	if (enemy_hero && enemy_hero->skill_mastery(PERK_GUARDIAN_ANGEL) > 0 && !enemy->guardian_angel_used()) return -1;
	return side;
}

// The dead or damaged stack of the starting army of the side with the most valuable losses, nullptr when there is none
static ICombatUnit* most_valuable_loss(ICombat* combat, int side) {
	const std::map<std::string, int>& starting = combat_starting_army(side);
	ICombatUnit* best = nullptr;
	int best_value = 0;
	SideUnits units(combat->army(side));
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (!unit || !is_creature(unit)) continue;
		auto entry = starting.find(unit_name(combat, unit));
		if (entry == starting.end()) continue;         // summoned
		int lost = entry->second - (unit->is_dead() ? 0 : unit->count());
		if (lost <= 0 || (unit->is_dead() && !can_resurrect_dead(combat, unit))) continue;
		int value = lost << ((ICombatStack*)unit->combat_stack())->tier();
		if (value > best_value) {
			best = unit;
			best_value = value;
		}
	}
	return best;
}

// Asked on every machine, from the world's update, when a combat could end. true: the Angel is at work.
static bool resurrect(Battle& battle) {
	ICombat* combat = battle.combat;
	int side = angel_side(combat);
	if (side < 0) return false;
	ICombatArmy* army = combat->army(side);
	if (army->guardian_angel_used()) return false;   // once per combat, as in a defeat
	ICombatUnit* target = most_valuable_loss(combat, side);
	army->set_guardian_angel_used();
	if (!target) {
		writeLog(INFO, "GuardianAngel: no losses to resurrect");
		return false;
	}
	std::string name = unit_name(combat, target);
	int before = target->is_dead() ? 0 : target->count();
	// written first: the screen adds the line of the resurrection when it plays it
	ICombatUnit* hero_unit = side_hero_unit(army);
	if (hero_unit) combat_log(battle, log_line, hero_unit, target);
	play_guardian_angel(army, target, battle.time);
	writeLog(INFO, "GuardianAngel: " + name + ", " + std::to_string(before) + " -> "
		+ std::to_string(target->is_dead() ? 0 : target->count()) + " creatures");
	return true;
}

SKILL(GuardianAngel) {
	events::on_combat_end_check(when::skill, resurrect);
}
