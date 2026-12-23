#include "pch.h"
#include "types/Spells.h"
#include "events/Stats.h"

// (159) Shackles of the Last Man: enemy creatures have -2 attack and defense. They show the effect
// SPELL_EFFECT_SHACKLES_OF_THE_LAST_MAN from the combat start, display only.

static const int combat_start_time = 10000;   // time of the combat start effects (as for the Frost freeze, sets/FrostSet.cpp)

typedef int(__cdecl* SpellCountFn)();
static const SpellCountFn spell_count = (SpellCountFn)0x00847890;  // func_GetSpellCount: size of the spell table

static bool has_shackles(IHero* enemy) {
	return enemy && enemy->has_artifact(ARTIFACT_SHACKLES_OF_THE_LAST_MAN);
}

static void lower_stat(CreatureStat& stat) {
	if (has_shackles(stat.enemy)) stat.value -= 2;
}

// An H5X effect ID has no behaviour in the engine: only an icon and a tooltip. Effects with an ID of 353 or above need the
// spell table expansion of the exe (heroes-expansion/game_binary/patches/h5toe/h5m_spells-count.yml): skipped without it.
static void show_effect(ICombatUnit* unit) {
	ICombatHero* enemy = ((ICombatCreature*)unit)->opponent();
	if (!enemy || !has_shackles(enemy->hero())) return;
	if (SPELL_EFFECT_SHACKLES_OF_THE_LAST_MAN >= spell_count()) return;
	unit->add_permanent_effect(SPELL_EFFECT_SHACKLES_OF_THE_LAST_MAN, 0, 0, 0, combat_start_time, enemy);
}

ARTIFACT(ShacklesOfTheLastMan) {
	stats::creature_attack.add(step::flat, lower_stat);
	stats::creature_defense.add(step::flat, lower_stat);
	events::on_unit_setup(when::artifact + 10, show_effect);
}
