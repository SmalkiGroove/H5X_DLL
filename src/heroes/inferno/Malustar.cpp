#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Malustar. Overheater: each Inferno creature of the hero explodes at the start of its turn. (The ice damage reduction is
// in patches/HeroSpecOverheater.cpp.)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the explosion is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Inferno/Malustar/Name.txt",
	L"{target} erupts." };

static void overheat(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!own.hero->has_spec(HERO_SPEC_INFERNAL_MACHINE)) return;
	if (unit->hero_interface() || !is_creature(unit) || creature_town(unit) != TOWN_INFERNO) return;
	combat_log(battle, log_line, own.hero_unit, unit);
	combat_visual(battle, unit, visual);
	use_ability(battle, unit, SPELL_ABILITY_EXPLOSION);
}

HERO(Malustar) {
	events::on_turn(when::specialization, overheat);
}
