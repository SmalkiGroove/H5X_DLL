#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (81) Runic War Axe: restores 25% of the missing mana every time an enemy stack is killed.

static const int mana_divisor = 4;        // 25% of the missing mana

static const TriggerVisual visual = { "/Text/Game/Artifacts/RunicWarAxe/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerLog log_line = { "/Text/Game/Artifacts/RunicWarAxe/Name.txt",
	L"{source} restores {value} mana." };

static void restore_mana(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() == own.army || !own.hero->has_artifact(ARTIFACT_RUNIC_WAR_AXE)) return;
	int mana = own.hero_unit->current_mana();
	int gain = (own.hero_unit->max_mana() - mana) / mana_divisor;
	if (gain <= 0) return;
	own.hero_unit->set_current_mana(mana + gain);
	combat_log(battle, log_line, own.hero_unit, nullptr, gain);
	combat_visual(battle, own.hero_unit, visual);
}

ARTIFACT(RunicWarAxe) {
	events::on_stack_death(when::artifact, restore_mana);
}
