#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"
#include "patches/LuaScript.h"
#include <set>

// (144) Sentinel's Blade: when the hero spawns a Blade Barrier, adjacent enemies are forced to attack it. Equipping the
// blade also teaches the spell.

// When the enemy stacks are forced to attack the barrier
static const TriggerVisual visual = { "/Text/Game/Artifacts/SentinelsBlade/Name.txt", SPELL_DIVINE_VENGEANCE, nullptr };
static const TriggerLog log_line = { "/Text/Game/Artifacts/SentinelsBlade/Name.txt",
	L"{target} is forced to attack the Blade Barrier." };

static PerCombat<std::set<std::string>> seen_spawns;      // script names of the spawned objects already handled

static void teach_spell(IHero* hero) {
	if (hero->has_artifact(ARTIFACT_SENTINELS_BLADE)) hero->learn_spell(SPELL_BLADE_BARRIER, true);
}

// Whether the tiles of two units touch (diagonals included). A size n unit covers x-n+1..x, y-n+1..y.
static bool adjacent(ICombatUnit* a, ICombatUnit* b) {
	int first[4] = { 0 };
	int second[4] = { 0 };
	a->position(first);
	b->position(second);
	int first_size = a->size();
	int second_size = b->size();
	for (int axis = 0; axis < 2; axis++) {
		if (first[axis] - first_size + 1 > second[axis] + 1) return false;
		if (first[axis] + 1 < second[axis] - second_size + 1) return false;
	}
	return true;
}

// The new Blade Barriers of the side are attacked by the enemy stacks next to them, once per stack. The attack costs the
// stack its turn.
static void force_attacks(Battle& battle, const HeroSide& own) {
	ICombatArmy* enemy_army = battle.combat->army(1 - own.side);
	if (!enemy_army || !own.hero->has_artifact(ARTIFACT_SENTINELS_BLADE)) return;

	std::vector<ICombatUnit*> barriers;
	{
		SideUnits units(own.army);
		for (int i = 0; i < units.size(); i++) {
			ICombatUnit* unit = units[i];
			if (!unit || !unit->spawn() || unit->is_dead()) continue;
			std::string name = unit_name(battle.combat, unit);
			if (!seen_spawns.value.insert(name).second) continue;
			if (name.find("SPELL_BLADE_BARRIER") != std::string::npos) barriers.push_back(unit);
		}
	}
	if (barriers.empty()) return;

	std::set<ICombatUnit*> attacked;
	for (ICombatUnit* barrier : barriers) {
		for (ICombatUnit* enemy : creature_stacks(enemy_army)) {
			if (engine_object_released((int*)barrier) || barrier->is_dead()) break;
			if (attacked.count(enemy) || !adjacent(enemy, barrier)) continue;
			if (attacked.empty()) combat_visual(battle, own.hero_unit, visual);
			attacked.insert(enemy);
			combat_log(battle, log_line, own.hero_unit, enemy);
			strike(battle, enemy, barrier);
			enemy->set_atb(0.0f);
		}
	}
	writeLog(INFO, "SentinelsBlade: " + std::to_string(attacked.size()) + " forced attacks");
}

ARTIFACT(SentinelsBlade) {
	events::on_between_actions(when::artifact, force_attacks);
	events::on_equip(when::artifact, teach_spell);
}
