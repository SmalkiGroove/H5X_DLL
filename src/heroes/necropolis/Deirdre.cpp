#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Deirdre (Nemor). Banshee: at the start of combat, 2% per hero level that the hero uses Banshee Howl, without spending
// their turn.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the howl is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Necropolis/Deirdre/Name.txt",
	L"{source} howls before the battle." };

static void first_howl(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_DARK_EMISSARY)) return;
	if (battle.random(100) >= 2 * own.hero->level()) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	use_ability(battle, own.hero_unit, SPELL_DEATH_SCREAM);
}

HERO(Deirdre) {
	events::on_combat_start(when::specialization, first_howl);
}
