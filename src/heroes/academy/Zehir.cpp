#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"
#include "skills/WarriorsOfTheElements.h"

// Zehir. Master of Elements: the hero casts Summon Elementals for free at the start of combat.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Academy/Zehir/Name.txt",
	L"{source} summons elementals." };

static void summon_elementals(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_MASTER_OF_ELEMENTS)) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	cast_free(battle, own.hero_unit, SPELL_SUMMON_ELEMENTALS, nullptr);
}

// The elementals of the Warriors perks come twice
static void more_elementals(MapHero& hero) {
	if (hero.hero->has_spec(HERO_SPEC_MASTER_OF_ELEMENTS)) add_weekly_elementals(hero);
}

HERO(Zehir) {
	events::on_new_week(when::specialization, more_elementals);
	events::on_combat_start(when::specialization, summon_elementals);
}
