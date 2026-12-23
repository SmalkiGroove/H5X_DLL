#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Laszlo. Infantry Commander: Footmen use Warm-Up at the start of combat.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // on the Footmen: the ability is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Haven/Laszlo/Name.txt",
	L"{target} uses Warm-Up." };

static void warm_up(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_FOOTMEN)) return;
	for (ICombatUnit* unit : creature_stacks(own.army, CREATURE_FOOTMAN)) {
		combat_log(battle, log_line, own.hero_unit, unit);
		combat_visual(battle, unit, visual);
		use_ability(battle, unit, SPELL_ABILITY_DASH);
	}
}

HERO(Laszlo) {
	events::on_combat_start(when::specialization, warm_up);
}
