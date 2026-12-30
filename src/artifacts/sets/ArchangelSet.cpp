#include "pch.h"
#include "events/Events.h"
#include "events/Stats.h"

// Archangel set (31), 5 pieces: what the Angel Wings give without wearing them: +10 to the primary attributes, Luck and
// Morale, and flight. Nothing more with the Angel Wings themselves.

static bool winged(IHero* hero) {
	return hero->artifact_set_count(ARTIFACT_SET_ARCHANGEL) >= 5 && !hero->has_artifact(ARTIFACT_ANGEL_WINGS);
}

static void attributes(HeroStat& stat) {
	if (winged(stat.hero)) stat.value += 10;
}

static void flight(HeroStat& stat) {
	if (winged(stat.hero)) stat.value = 2;
}

// The maximum mana the game keeps follows the Knowledge
static void equipment(IHero* hero) {
	*hero->max_mana_cache() = hero->max_mana(hero->knowledge());
}

ARTIFACT_SET(ArchangelSet) {
	stats::primary_attack.add(step::flat, attributes);
	stats::primary_defense.add(step::flat, attributes);
	stats::primary_spellpower.add(step::flat, attributes);
	stats::primary_knowledge.add(step::flat, attributes);
	stats::hero_luck.add(step::flat, attributes);
	stats::hero_morale.add(step::flat, attributes);
	stats::movement_type.add(step::flat, flight);
	events::on_equip(when::artifact, equipment);
}
