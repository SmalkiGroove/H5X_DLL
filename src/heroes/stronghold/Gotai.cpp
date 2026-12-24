#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Gotai. The New Khan: shouts a Battlecry at the start of combat. (The warcry costs and rage of the specialization are not
// combat effects of this file.)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the warcry is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Gottai/Name.txt",
	L"{source} shouts for battle." };

static void war_leader(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_WAR_LEADER)) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	warcry(battle, own.hero_unit, SPELL_WARCRY_BATTLECRY);
}

HERO(Gotai) {
	events::on_combat_start(when::specialization, war_leader);
}
