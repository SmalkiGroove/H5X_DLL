#include "pch.h"
#include "types/Creatures.h"
#include "types/Abilities.h"
#include "types/HeroClasses.h"
#include "events/Stats.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Necropolis set (14), 4 pieces: a stack of Bone Dragons (hero level) is summoned when combat starts; Spectral Dragons for
// a Necropolis hero.
// 6 pieces: the hero's creatures are undead. 6 pieces + Necropolis hero: they all have Regeneration too.

static int necro_pieces(IHero* hero) {
	return hero ? hero->artifact_set_count(ARTIFACT_SET_NECRO) : 0;
}

static bool is_necropolis_class(IHero* hero) {
	int hero_class = hero->hero_class();
	return hero_class == HERO_CLASS_NECROPOLIS_MIGHT || hero_class == HERO_CLASS_NECROPOLIS_MAGIC;
}

// Abilities 10 / 60 (6 pieces)
static int necro_ability(ICombatUnit* unit, int ability) {
	if (ability != ABILITY_UNDEAD && ability != ABILITY_REGENERATION) return 0;
	IHero* hero = owner_hero(unit);
	if (necro_pieces(hero) < 6) return 0;
	if (ability == ABILITY_UNDEAD) return 1;
	// every creature is undead with 6 pieces, natives and granted alike
	return is_necropolis_class(hero);
}

static void grant_ability(ListAbilityQuery& rule) {
	if (necro_ability(rule.unit, rule.ability)) rule.granted = true;
}

static const TriggerVisual visual = { nullptr, 0, nullptr };     // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Artfsets/4/Name.txt",
	L"{source} summons {target} ({value})." };

static void summon_dragons(Battle& battle, const HeroSide& own) {
	if (own.hero->artifact_set_count(ARTIFACT_SET_NECRO) < 4 || own.hero->level() <= 0) return;
	bool necropolis = is_necropolis_class(own.hero);
	combat_visual(battle, own.hero_unit, visual);
	summon_stack(battle, own, necropolis ? CREATURE_HORROR_DRAGON : CREATURE_BONE_DRAGON, own.hero->level(), 0, log_line);
}

ARTIFACT_SET(NecroSet) {
	stats::creature_list_ability.add(step::rule, grant_ability);
	events::on_combat_start(when::artifact + 10, summon_dragons);
}
