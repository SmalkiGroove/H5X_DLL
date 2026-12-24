#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Kragh. Battle Commander: Rallying Cry on each turn of the hero, who keeps the turn. (The starting ATB and the orcs
// gained after a victory are not combat effects of this file.)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the warcry is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Kragh/Name.txt",
	L"{source} rallies the troops." };

static void rally(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_WAYLAYER)) return;
	combat_log(battle, log_line, unit);
	combat_visual(battle, unit, visual);
	warcry(battle, unit, SPELL_WARCRY_RALLING_CRY);
}

HERO(Kragh) {
	events::on_turn(when::specialization, rally);
}
