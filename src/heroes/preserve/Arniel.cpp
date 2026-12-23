#include "pch.h"
#include "types/Creatures.h"
#include "skills/Houndmasters.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Arniel. Wolf Tamer: Houndmasters brings two stacks of Wolves, and when friendly Wolves die, up to 2 other Wolf stacks
// immediately attack the enemy closest to the dead Wolves' position. No specialization ID in the hero data: Arniel by name.

static const int avengers = 2;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the attack is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Preserve/Arniel/Name.txt",
	L"{source} avenges the pack." };

static void two_packs(Battle& battle, const HeroSide& own, HoundPack& pack) {
	if (is_hero_named(own.hero, "Arniel")) pack.stacks = 2;
}

static void revenge(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() != own.army || !is_creature(dead) || creature_type(dead) != CREATURE_WOLF) return;
	if (!is_hero_named(own.hero, "Arniel")) return;
	int fallen[4] = { 0 };
	dead->position(fallen);
	ICombatUnit* target = nullptr;
	int closest = 0;
	for (ICombatUnit* enemy : creature_stacks(battle.combat->army(1 - own.side))) {
		int cell[4] = { 0 };
		enemy->position(cell);
		int dx = cell[0] - fallen[0], dy = cell[1] - fallen[1];
		int distance = dx * dx + dy * dy;
		if (!target || distance < closest) {
			target = enemy;
			closest = distance;
		}
	}
	if (!target) return;
	int attacked = 0;
	for (ICombatUnit* wolves : creature_stacks(own.army)) {
		if (attacked == avengers || target->is_dead()) break;
		if (wolves == dead || creature_type(wolves) != CREATURE_WOLF) continue;
		ICombatCommand* charge = plan_charge(battle, wolves, target);
		if (!charge) continue;
		combat_log(battle, log_line, wolves, target);
		combat_visual(battle, wolves, visual);
		run_walk(battle, wolves, charge);
		attacked++;
	}
}

HERO(Arniel) {
	houndmasters_pack.tune(two_packs);
	events::on_stack_death(when::specialization, revenge);
}
