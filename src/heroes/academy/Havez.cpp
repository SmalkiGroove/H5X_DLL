#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Havez. Gremlin Master: on each turn of the hero, a stack of Gremlins shoots a random enemy creature, its ATB
// unchanged. A stack that has shot waits one hero turn before it can again. A blinded stack, or one with an enemy next
// to it, does not shoot.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the shot is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Academy/Havez/Name.txt",
	L"{source} shoots at {target}." };

struct LastShooters { ICombatUnit* side[2]; };      // on the previous turn of each hero
static PerCombat<LastShooters> last;

static void gremlin_shot(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_GREMLINS)) return;
	std::vector<ICombatUnit*> ready;
	for (ICombatUnit* gremlins : creature_stacks(own.army, CREATURE_GREMLIN)) {
		if (gremlins == last.value.side[own.side] || gremlins->active_buff(SPELL_BLIND)) continue;
		if (enemy_adjacent(gremlins)) continue;
		ready.push_back(gremlins);
	}
	last.value.side[own.side] = nullptr;
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (ready.empty() || enemies.empty()) return;
	ICombatUnit* shooter = ready[battle.random((int)ready.size())];
	ICombatUnit* target = enemies[battle.random((int)enemies.size())];
	last.value.side[own.side] = shooter;
	combat_log(battle, log_line, shooter, target);
	combat_visual(battle, shooter, visual);
	shoot(battle, shooter, target);
}

HERO(Havez) {
	events::on_turn(when::specialization, gremlin_shot);
}
