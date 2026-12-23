#include "pch.h"
#include "types/Creatures.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Davius. Tawny Trainer: all Rakshasas use Warm-Up at the start of combat. No specialization ID in the hero's data:
// recognized by the script name.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // on the Rakshasas: the ability is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Academy/Davius/Name.txt",
	L"{target} uses Warm-Up." };

static void warm_up(Battle& battle, const HeroSide& own) {
	if (!is_hero_named(own.hero, "Davius")) return;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_RAKSHASA)) {
		combat_log(battle, log_line, own.hero_unit, unit);
		combat_visual(battle, unit, visual);
		use_ability(battle, unit, SPELL_ABILITY_DASH);
	}
}

HERO(Davius) {
	events::on_combat_start(when::specialization, warm_up);
}
