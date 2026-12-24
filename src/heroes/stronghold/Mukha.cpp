#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Mukha (Mokka). Daughter of Thunder: on each turn of the hero, a Lightning Bolt at a random enemy creature, for its mana
// cost. The hero keeps the turn. (The damage of the lightning spells is in patches/HeroSpecStormcaller.cpp.)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the spell is enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Stronghold/Mokka/Name.txt",
	L"{source} calls the thunder on {target}." };

static void thunder(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_spec(HERO_SPEC_STORMCALLER)) return;
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (enemies.empty()) return;
	int cost = spell_cost(unit, SPELL_LIGHTNING_BOLT);
	int mana = unit->current_mana();
	if (mana < cost) return;
	ICombatUnit* target = enemies[battle.random((int)enemies.size())];
	combat_log(battle, log_line, unit, target);
	combat_visual(battle, unit, visual);
	if (cast_free(battle, unit, SPELL_LIGHTNING_BOLT, target)) unit->set_current_mana(mana - cost);
}

HERO(Mukha) {
	events::on_turn(when::specialization, thunder);
}
