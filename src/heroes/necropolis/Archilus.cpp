#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Archilus. Avatar of Death: the hero summons the Avatar of Death at the start of combat, for its mana cost (by the hero
// level). If it dies, the hero casts Sorrow on every enemy creature, without mana, and loses all their mana.

static const int sorrow_delay = 150;     // between two casts, so that they overlap (milliseconds)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the avatar and the spells are enough
static const TriggerLog summon_line = { "/Text/Game/Heroes/Specializations/Necropolis/Archilus/Name.txt",
	L"{source} calls the Avatar of Death." };
static const TriggerLog death_line = { "/Text/Game/Heroes/Specializations/Necropolis/Archilus/Name.txt",
	L"{target} has fallen: sorrow takes the enemy." };

static void call_avatar(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_AVATAR_OF_DEATH)) return;
	int cost = spell_cost(own.hero_unit, SPELL_ABILITY_AVATAR_OF_DEATH);
	int mana = own.hero_unit->current_mana();
	if (mana < cost) {
		writeLog(INFO, "Archilus: " + std::to_string(mana) + " mana, the Avatar of Death costs " + std::to_string(cost));
		return;
	}
	combat_log(battle, summon_line, own.hero_unit);
	combat_visual(battle, own.hero_unit, visual);
	use_ability(battle, own.hero_unit, SPELL_ABILITY_AVATAR_OF_DEATH);
	own.hero_unit->set_current_mana(mana - cost);
}

static void avatar_falls(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() != own.army || !is_creature(dead) || creature_type(dead) != CREATURE_AVATAR_OF_DEATH) return;
	if (!own.hero->has_spec(HERO_SPEC_AVATAR_OF_DEATH)) return;
	combat_log(battle, death_line, own.hero_unit, dead);
	own.hero_unit->set_current_mana(0);
	int time = battle.start();
	for (ICombatUnit* enemy : creature_stacks(battle.combat->army(1 - own.side))) {
		if (cast_free(battle, own.hero_unit, SPELL_SORROW, enemy, time)) time += sorrow_delay;
	}
}

HERO(Archilus) {
	events::on_combat_start(when::specialization, call_avatar);
	events::on_stack_death(when::specialization, avatar_falls);
}
