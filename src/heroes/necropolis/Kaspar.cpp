#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Kaspar (Gles). Embalmer: with Plague Tent, the First Aid Tent uses it on a random enemy at the start of combat. Each
// turn of the hero, with a First Aid Tent, mana comes back: 1 + the mastery of Dark Magic.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the ability is enough
static const TriggerVisual mana_visual = { nullptr, SPELL_SPIRIT_LINK, nullptr };      // on who gets the mana
static const TriggerLog plague_line = { "/Text/Game/Heroes/Specializations/Necropolis/Kaspar/Name.txt",
	L"{source} spreads the plague to {target}." };
static const TriggerLog mana_line = { "/Text/Game/Heroes/Specializations/Necropolis/Kaspar/Name.txt",
	L"{source} recovers {value} mana." };

static void plague_first(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_EMPIRIC) || !is_necropolis(own.hero)
		|| !own.hero->skill_mastery(PERK_PLAGUE_TENT)) return;
	ICombatUnit* tent = side_war_machine(own.army, WAR_MACHINE_FIRST_AID_TENT);
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (!tent || enemies.empty()) return;
	ICombatUnit* target = enemies[battle.random((int)enemies.size())];
	combat_log(battle, plague_line, tent, target);
	combat_visual(battle, tent, visual);
	use_ability(battle, tent, SPELL_EFFECT_FIRST_AID_TENT_PLAGUE, target);
}

static void embalm(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_EMPIRIC) || !is_necropolis(own.hero)) return;
	ICombatUnit* tent = side_war_machine(own.army, WAR_MACHINE_FIRST_AID_TENT);
	if (!tent || tent->is_dead()) return;
	int mana = unit->current_mana();
	int missing = unit->max_mana() - mana;
	int gain = 1 + own.hero->skill_mastery(SKILL_DARK_MAGIC);
	if (gain > missing) gain = missing;
	if (gain <= 0) return;
	combat_log(battle, mana_line, unit, nullptr, gain);
	combat_visual(battle, unit, mana_visual);
	unit->set_current_mana(mana + gain);
}

HERO(Kaspar) {
	events::on_combat_start(when::specialization, plague_first);
	events::on_turn(when::upkeep, embalm);
}
