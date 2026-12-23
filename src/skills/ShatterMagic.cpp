#include "pch.h"
#include "types/Spells.h"
#include "skills/ShatterMagic.h"
#include "combat/CombatFeedback.h"

// (249) Shatter Magic: burns 10 / 20 / 30% of the total mana of the enemy casters at the start of combats, the enemy hero
// included.

Tunable<int> shatter_magic_hero_burn;

static const int percent_per_mastery = 10;

// One per mastery (index 0 = basic): the signs on each enemy that loses mana, and the log lines
static const TriggerVisual visuals[3] = {
	{ "/Text/Game/Skills/Common/ShatterMagic/1/Name.txt", SPELL_DISPEL, nullptr },
	{ "/Text/Game/Skills/Common/ShatterMagic/2/Name.txt", SPELL_DISPEL, nullptr },
	{ "/Text/Game/Skills/Common/ShatterMagic/3/Name.txt", SPELL_DISPEL, nullptr },
};
static const TriggerLog log_lines[3] = {
	{ "/Text/Game/Skills/Common/ShatterMagic/1/Name.txt", L"{target} loses {value} mana." },
	{ "/Text/Game/Skills/Common/ShatterMagic/2/Name.txt", L"{target} loses {value} mana." },
	{ "/Text/Game/Skills/Common/ShatterMagic/3/Name.txt", L"{target} loses {value} mana." },
};

static void burn_mana(Battle& battle, const HeroSide& own, ICombatUnit* target, int burn, int mastery) {
	int mana = target->current_mana();
	if (burn > mana) burn = mana;
	if (burn <= 0) return;
	target->set_current_mana(mana - burn);
	combat_log(battle, log_lines[mastery - 1], own.hero_unit, target, burn);
	combat_visual(battle, target, visuals[mastery - 1]);
}

static void shatter(Battle& battle, const HeroSide& own) {
	int mastery = own.hero->skill_mastery(SKILL_SHATTER_MAGIC);
	ICombatArmy* enemy = battle.combat->army(1 - own.side);
	if (mastery < 1 || !enemy) return;
	if (mastery > 3) mastery = 3;
	int percent = percent_per_mastery * mastery;

	ICombatUnit* enemy_hero = side_hero_unit(enemy);
	if (enemy_hero) {
		int burn = (enemy_hero->max_mana() * percent + 50) / 100;
		burn_mana(battle, own, enemy_hero, shatter_magic_hero_burn.apply(battle, own, burn), mastery);
	}
	for (ICombatUnit* unit : creature_stacks(enemy)) {
		burn_mana(battle, own, unit, (unit->max_mana() * percent + 50) / 100, mastery);
	}
}

SKILL(ShatterMagic) {
	events::on_combat_start(when::skill, shatter);
}
