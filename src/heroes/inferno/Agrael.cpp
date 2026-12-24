#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Agrael. Incendiary: on each of the first 3 turns of the hero, a Fireball at a random enemy creature, without mana and
// for half of the ATB only: the hero's turn is over, half of the bar left. Brand has the same specialization: told apart
// by the class.

static const int fireballs = 3;
static const float atb_left = 0.5f;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Inferno/Agrael/Name.txt",
	L"{source} hurls a fireball at {target}." };

struct Thrown { int side[2]; };
static PerCombat<Thrown> thrown;

static void incendiary(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_WEILDER_OF_FIRE) || !is_inferno(own.hero)) return;
	if (thrown.value.side[own.side] >= fireballs) return;
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (enemies.empty()) return;
	ICombatUnit* target = enemies[battle.random((int)enemies.size())];
	int cell[4] = { 0 };
	target->position(cell);
	combat_log(battle, log_line, unit, target);
	combat_visual(battle, unit, visual);
	if (!cast_free_at(battle, unit, SPELL_FIREBALL, cell[0], cell[1])) return;
	thrown.value.side[own.side]++;
	// the control goes to the next unit (events/CombatHooks.cpp)
	skip_turn(battle, unit, atb_left);
}

HERO(Agrael) {
	events::on_turn(when::specialization, incendiary);
}
