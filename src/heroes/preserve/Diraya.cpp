#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Diraya (Dirael). Swarm Queen: spawns 2 Hives near the enemy positions when combat starts. Each hero turn regenerates
// 1 mana every 5 levels (starting at 1) to all Sprites, and on their turn Sprites regenerate hero mana equal to 10% of
// their amount.

static const int attacker_edge = 2;        // the columns at the two ends of the battlefield
static const int defender_edge = 15;
static const int bottom_row = 1;
static const int top_row = 11;

static const TriggerVisual hive_visual = { nullptr, 0, nullptr };                      // the spell is enough
static const TriggerVisual mana_visual = { nullptr, SPELL_SPIRIT_LINK, nullptr };      // on who gets the mana
static const TriggerLog hive_log = { "/Text/Game/Heroes/Specializations/Preserve/Dirael/Name.txt",
	L"{source} spawns a hive." };
static const TriggerLog sprite_log = { "/Text/Game/Heroes/Specializations/Preserve/Dirael/Name.txt",
	L"{target} regains {value} mana." };
static const TriggerLog hero_log = { "/Text/Game/Heroes/Specializations/Preserve/Dirael/Name.txt",
	L"{source} restores {value} mana to the hero." };

// A hive on the cell, or on the nearest free one
static void spawn_hive(Battle& battle, const HeroSide& own, int x, int y) {
	if (!nearest_free_cell(battle.combat, x, y)) return;
	combat_log(battle, hive_log, own.hero_unit);
	combat_visual(battle, own.hero_unit, hive_visual);
	cast_free_at(battle, own.hero_unit, SPELL_SUMMON_HIVE, x, y);
}

static void hives(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_CALL_OF_THE_WASP)) return;
	int column = own.side == 0 ? defender_edge : attacker_edge;       // the enemy's end of the battlefield
	spawn_hive(battle, own, column, bottom_row);
	spawn_hive(battle, own, column, top_row);
}

// Restores up to `amount` mana, the line naming source and unit
static void give_mana(Battle& battle, const TriggerLog& log, ICombatUnit* source, ICombatUnit* unit, int amount) {
	int mana = unit->current_mana();
	int gain = unit->max_mana() - mana;
	if (gain > amount) gain = amount;
	if (gain <= 0) return;
	unit->set_current_mana(mana + gain);
	combat_log(battle, log, source, unit, gain);
	combat_visual(battle, unit, mana_visual);
}

static void symbiosis(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!own.hero->has_spec(HERO_SPEC_CALL_OF_THE_WASP)) return;
	if (unit->hero_interface()) {
		int amount = 1 + own.hero->level() / 5;
		for (ICombatUnit* sprites : creature_stacks(own.army, CREATURE_PIXIE)) {
			if (creature_type(sprites) == CREATURE_SPRITE) give_mana(battle, sprite_log, unit, sprites, amount);
		}
	} else if (is_creature(unit) && creature_type(unit) == CREATURE_SPRITE) {
		give_mana(battle, hero_log, unit, own.hero_unit, unit->count() / 10);
	}
}

HERO(Diraya) {
	events::on_combat_start(when::specialization, hives);
	events::on_turn(when::specialization, symbiosis);
}
