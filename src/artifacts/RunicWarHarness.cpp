#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (82) Runic War Harness: restores 5% of the maximum mana per combat turn.

static const int mana_divisor = 20;       // 5% of the maximum

static const TriggerVisual visual = { "/Text/Game/Artifacts/RunicWarHarness/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerLog log_line = { "/Text/Game/Artifacts/RunicWarHarness/Name.txt",
	L"{source} restores {value} mana." };

static void restore_mana(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_artifact(ARTIFACT_RUNIC_WAR_HARNESS)) return;
	int missing = unit->max_mana() - unit->current_mana();
	int gain = unit->max_mana() / mana_divisor;
	if (gain > missing) gain = missing;
	if (gain <= 0) return;
	unit->set_current_mana(unit->current_mana() + gain);
	combat_log(battle, log_line, unit, nullptr, gain);
	combat_visual(battle, unit, visual);
}

ARTIFACT(RunicWarHarness) {
	events::on_turn(when::upkeep + 10, restore_mana);     // after the Magic Stick
}
