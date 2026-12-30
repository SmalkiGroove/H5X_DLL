#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Genji set (22), 4 pieces: when an enemy stack is killed, the hero gains 100% ATB and 10 + level mana, above the maximum
// if need be. After a victory the mana above the maximum turns into experience, 100 per point.

static const int base_mana = 10;            // plus the hero level

static const TriggerVisual visual = { "/Text/Game/Artfsets/12/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerLog log_line = { "/Text/Game/Artfsets/12/Name.txt",
	L"{source} gains {value} mana and acts next." };

static void gain(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() == own.army || own.hero->artifact_set_count(ARTIFACT_SET_GENJI) < 4) return;
	int mana = base_mana + own.hero->level();
	own.hero_unit->set_current_mana(own.hero_unit->current_mana() + mana);
	own.hero_unit->set_atb(atb_full);
	combat_log(battle, log_line, own.hero_unit, nullptr, mana);
	combat_visual(battle, own.hero_unit, visual);
}

static void convert_mana(MapHero& hero, const events::CombatEnd& combat) {
	if (!combat.won || hero.hero->artifact_set_count(ARTIFACT_SET_GENJI) < 4) return;
	int maximum = hero.hero->mana_points();
	int excess = hero.hero->current_mana() - maximum;
	if (excess <= 0) return;
	hero.hero->set_current_mana(maximum);
	hero.add_experience(100 * excess);
}

ARTIFACT_SET(GenjiSet) {
	events::on_after_combat(when::artifact, convert_mana);
	// after the War Axe, which restores a part of the missing mana: this one may go above the maximum
	events::on_stack_death(when::artifact + 10, gain);
}
