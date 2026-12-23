#include "pch.h"
#include "types/Skills.h"
#include "types/Spells.h"
#include "events/Stats.h"

// Spirit set (26), 5 pieces:
// - enemy creatures are under Sorrow for the whole combat, as cast by the hero (Dark Magic mastery, spellpower at combat
//   start): the morale / luck penalty of the Sorrow <damage> table (Base by mastery + PerPower x spellpower). Creatures
//   immune to Sorrow (func_ComputeSpellHitChance 100) are spared.
// - enemy creatures have -20% attack and defense.

static const float enemy_stat_multiplier = 0.8f;
static const int combat_start_time = 10000;   // time of the combat start effects (as for the Frost freeze, FrostSet.cpp)

static bool has_spirit_set(IHero* hero) {
	return hero && hero->artifact_set_count(ARTIFACT_SET_SPIRIT) >= 5;
}

static void lower_stat(CreatureStat& stat) {
	if (has_spirit_set(stat.enemy)) stat.value = (int)(stat.value * enemy_stat_multiplier);
}

static void add_sorrow(ICombatUnit* unit) {
	ICombatHero* enemy = ((ICombatCreature*)unit)->opponent();
	IHero* hero = enemy ? enemy->hero() : nullptr;
	if (!has_spirit_set(hero)) return;
	if (spell_hit_chance(unit, SPELL_SORROW, enemy) >= 100) return;
	// Sorrow reads its mastery in the effect value (+0x20) and its spellpower at +0x28 (0x00989DA1 / 0x0098A2F4)
	unit->add_permanent_effect(SPELL_SORROW, hero->skill_mastery(SKILL_DARK_MAGIC), 0, hero->spellpower(),
		combat_start_time, enemy);
}

ARTIFACT_SET(SpiritSet) {
	// after the percentages of single artifacts (Ogre Shield / Club)
	stats::creature_attack.add(step::percent + 10, lower_stat);
	stats::creature_defense.add(step::percent + 10, lower_stat);
	events::on_unit_setup(when::artifact, add_sorrow);
}
