#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (80) Beginner Magic Stick: restores 2 mana per combat turn of the hero.

static const int restored_mana = 2;

static const TriggerVisual visual = { "/Text/Game/Artifacts/BeginnerMagicStick/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerLog log_line = { "/Text/Game/Artifacts/BeginnerMagicStick/Name.txt",
	L"{source} restores {value} mana." };

static void restore_mana(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !own.hero->has_artifact(ARTIFACT_BEGINNER_MAGIC_STICK)) return;
	int missing = unit->max_mana() - unit->current_mana();
	int gain = missing < restored_mana ? missing : restored_mana;
	if (gain <= 0) return;
	unit->set_current_mana(unit->current_mana() + gain);
	combat_log(battle, log_line, unit, nullptr, gain);
	combat_visual(battle, unit, visual);
}

ARTIFACT(BeginnerMagicStick) {
	events::on_turn(when::upkeep, restore_mana);
}
