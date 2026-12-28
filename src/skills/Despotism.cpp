#include "pch.h"
#include "events/Events.h"
#include "events/Stats.h"

// Despotism: -1 morale to the hero's troops. After a battle the hero's highest primary attribute gets a bonus, until the
// next one: +1 / +2 / +3, and 1 more for every 1000 / 800 / 600 creatures in the army.

static void lower_morale(HeroStat& stat) {
	if (stat.hero->skill_mastery(SKILL_DESPOTISM) > 0) stat.value -= 1;
}

static const char* const saved_stat = "despotism_stat";
static const char* const saved_bonus = "despotism_bonus";

static void after_combat(MapHero& hero, const events::CombatEnd& combat) {
	int mastery = hero.skill(SKILL_DESPOTISM);
	if (!combat.won || mastery == 0) return;
	PrimaryStat previous_stat = (PrimaryStat)hero.saved(saved_stat);
	int previous = hero.saved(saved_bonus);
	int bonus = mastery + hero.army_size() / (1200 - 200 * mastery);

	// The highest attribute without the previous bonus; on a tie the bonus stays where it is
	const PrimaryStat choices[] = { PRIMARY_ATTACK, PRIMARY_DEFENSE, PRIMARY_SPELLPOWER, PRIMARY_KNOWLEDGE };
	const int values[] = { hero.hero->attack(), hero.hero->defense(), hero.hero->spellpower(), hero.hero->knowledge() };
	PrimaryStat highest = PRIMARY_ATTACK;
	int best = -1;
	for (int i = 0; i < 4; i++) {
		int value = values[i] - (choices[i] == previous_stat ? previous : 0);
		if (value > best || (value == best && previous > 0 && choices[i] == previous_stat)) {
			best = value;
			highest = choices[i];
		}
	}
	if (highest == previous_stat && bonus == previous) return;

	if (previous > 0) hero.add_stat(previous_stat, -previous);
	hero.add_stat(highest, bonus);
	hero.save(saved_stat, highest);
	hero.save(saved_bonus, bonus);
	// The maximum mana the game keeps follows the Knowledge
	*hero.hero->max_mana_cache() = hero.hero->max_mana(hero.hero->knowledge());
}

SKILL(Despotism) {
	stats::hero_morale.add(step::flat, lower_morale);
	events::on_after_combat(when::skill, after_combat);
}
