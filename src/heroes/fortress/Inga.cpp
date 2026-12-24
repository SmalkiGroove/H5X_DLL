#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "events/Stats.h"
#include "combat/CombatFeedback.h"

// Inga (Una). World Breaker: on each turn of the hero, Earth Shatter on random areas of the battlefield, 1 + 1 every 10
// hero levels, without mana and with a spellpower equal to the hero level.

static const int first_column = 2;         // the cells of the battlefield an area can be centred on
static const int last_column = 15;
static const int first_row = 1;
static const int last_row = 11;

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Fortress/Inga/Name.txt",
	L"{source} shatters the ground." };

static bool shattering = false;            // the casts of the specialization are being computed

static void shatter_spellpower(HeroSpellpower& stat) {
	if (shattering && stat.spell && get_spell_id(stat.spell) == SPELL_EARTH_SHATTER) stat.value = stat.hero->level();
}

static void world_breaker(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_DISRUPTER)) return;
	combat_log(battle, log_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	int areas = 1 + own.hero->level() / 10;
	shattering = true;
	for (int area = 0; area < areas; area++) {
		int x = first_column + battle.random(last_column - first_column + 1);
		int y = first_row + battle.random(last_row - first_row + 1);
		cast_free_at(battle, own.hero_unit, SPELL_EARTH_SHATTER, x, y);
	}
	shattering = false;
}

HERO(Inga) {
	events::on_turn(when::specialization, world_breaker);
	stats::hero_spellpower.add(step::flat, shatter_spellpower);      // after the percentages: the level is the result
}
