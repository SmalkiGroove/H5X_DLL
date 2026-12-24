#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "events/Stats.h"
#include "combat/CombatFeedback.h"

// Kujin. Shaman Matriarch (Researcher): the caster creatures of the hero have twice their mana and spellpower. The hero
// gains 1 + 1 mana every 4 hero levels at each turn of the hero, the Shamans 1 + 1 every 8 levels at each of theirs,
// above their maximum too.

static const TriggerVisual visual = { nullptr, SPELL_SPIRIT_LINK, nullptr };      // on who gets the mana
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Kujin/Name.txt",
	L"{source} gathers {value} mana." };

static void casters(HeroRule& rule) {
	if (rule.hero->has_spec(HERO_SPEC_RESEARCHER)) rule.value = true;
}

static void gather_mana(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!own.hero->has_spec(HERO_SPEC_RESEARCHER)) return;
	int gain;
	if (unit->hero_interface()) gain = 1 + own.hero->level() / 4;
	else if (is_creature(unit) && creature_family(unit) == CREATURE_SHAMAN) gain = 1 + own.hero->level() / 8;
	else return;
	combat_log(battle, log_line, unit, nullptr, gain);
	combat_visual(battle, unit, visual);
	unit->set_current_mana(unit->current_mana() + gain);
}

HERO(Kujin) {
	stats::casters_doubled.add(step::rule, casters);
	events::on_turn(when::upkeep, gather_mana);
}
