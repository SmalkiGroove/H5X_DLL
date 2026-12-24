#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Vladimir (Pelt). Shroud of Fear: at the start of combat, an enemy Skeleton appears and the hero strikes it down.
// It is added as an ordinary creature: a summoned one appears and vanishes with the game's gating effect.

static const int column = 6;       // from the enemy's end of the battlefield

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the attack is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Necropolis/Vladimir/Name.txt",
	L"{source} makes an example of a {target}." };

static void shroud_of_fear(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_BLOODDRINKER)) return;
	ICombatUnit* skeleton = add_stack_at_side(battle, 1 - own.side, CREATURE_SKELETON, 1, column, false);
	if (!skeleton) return;
	combat_log(battle, log_line, own.hero_unit, skeleton);
	combat_visual(battle, own.hero_unit, visual);
	hero_attack(battle, own.hero_unit, skeleton);
}

HERO(Vladimir) {
	events::on_combat_start(when::specialization, shroud_of_fear);
}
