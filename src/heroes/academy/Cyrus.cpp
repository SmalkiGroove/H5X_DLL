#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Cyrus. Mentor: at the start of combat, all Mages cast Fist of Wrath on a random enemy and Deflect Arrows on
// themselves, without mana.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // on the Mages: the spells are enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Academy/Cyrus/Name.txt",
	L"{source} casts on {target} and protects itself." };

static void mages_cast(Battle& battle, const HeroSide& own) {
	if (!own.hero->has_spec(HERO_SPEC_MAGES)) return;
	for (ICombatUnit* mage : creature_stacks(own.army, CREATURE_MAGI)) {
		std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
		if (enemies.empty()) return;
		ICombatUnit* target = enemies[battle.random((int)enemies.size())];
		combat_log(battle, log_line, mage, target);
		combat_visual(battle, mage, visual);
		cast_free(battle, mage, SPELL_MAGIC_FIST, target);
		cast_free(battle, mage, SPELL_DEFLECT_ARROWS, mage);
	}
}

HERO(Cyrus) {
	events::on_combat_start(when::specialization, mages_cast);
}
