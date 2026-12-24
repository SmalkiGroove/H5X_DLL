#include "pch.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Urghat. Exhauster: the enemy hero's ATB stays empty until the first turn of the hero, start of combat bonuses included.
// (The speed of the enemy creatures is in patches/HeroSpecExhauster.cpp.)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // on the enemy hero
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Urghat/Name.txt",
	L"{source} exhausts {target}." };

struct Started { bool side[2]; };          // the hero of the side has had a turn
static PerCombat<Started> started;

// The enemy hero the Exhauster of this side still holds back, nullptr without one
static ICombatUnit* held_hero(Battle& battle, const HeroSide& own) {
	HeroSide enemy;
	if (!own.hero->has_spec(HERO_SPEC_PRUDENT) || started.value.side[own.side]) return nullptr;
	if (!hero_side(battle.combat, 1 - own.side, enemy)) return nullptr;
	// two Exhausters would hold each other back for ever
	return enemy.hero->has_spec(HERO_SPEC_PRUDENT) ? nullptr : enemy.hero_unit;
}

static void exhaust(Battle& battle, const HeroSide& own) {
	ICombatUnit* held = held_hero(battle, own);
	if (!held) return;
	combat_log(battle, log_line, own.hero_unit, held);
	combat_visual(battle, held, visual);
	held->set_atb(0.0f);
}

static void keep_exhausted(Battle& battle, const HeroSide& own) {
	ICombatUnit* held = held_hero(battle, own);
	if (held && held->atb() > 0.0f) held->set_atb(0.0f);
}

static void hero_turns(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface()) return;
	HeroSide enemy;
	if (hero_side(battle.combat, 1 - own.side, enemy) && held_hero(battle, enemy) == unit) {
		// the control goes to the next unit (events/CombatHooks.cpp)
		skip_turn(battle, unit, 0.0f);
		return;
	}
	started.value.side[own.side] = true;
}

HERO(Urghat) {
	events::on_combat_start(when::answer, exhaust);      // after the start of combat ATB of the enemy hero
	events::on_between_actions(when::answer, keep_exhausted);
	events::on_turn(when::passive, hero_turns);
}
