#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Karli (Skeggy). Sharp Blade: on each turn of a Spearwielder stack with more creatures than their weekly growth + the
// hero level, the hero uses Coordination on it.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the effect of Coordination is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Karli/Name.txt",
	L"{target} fights in coordination." };

static void coordination(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!is_creature(unit) || creature_family(unit) != CREATURE_AXE_FIGHTER) return;
	if (!own.hero->has_spec(HERO_SPEC_AXE_MASTER)) return;
	if (unit->count() <= combat_stack_of(unit)->creature()->weekly_growth() + own.hero->level()) return;
	combat_log(battle, log_line, own.hero_unit, unit);
	combat_visual(battle, unit, visual);
	use_ability(battle, own.hero_unit, SPELL_EFFECT_COORDINATION, unit);     // the perk's ability, not a spell
}

HERO(Karli) {
	events::on_turn(when::specialization, coordination);
}
