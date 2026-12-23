#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroClasses.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// Necropolis set (14), 4 pieces: a stack of Bone Dragons (hero level) is summoned when combat starts; Spectral Dragons for
// a Necropolis hero.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Artfsets/4/Name.txt",
	L"{source} summons {target} ({value})." };

static void summon_dragons(Battle& battle, const HeroSide& own) {
	if (own.hero->artifact_set_count(ARTIFACT_SET_NECRO) < 4 || own.hero->level() <= 0) return;
	int hero_class = own.hero->hero_class();
	bool necropolis = hero_class == HERO_CLASS_NECROPOLIS_MIGHT || hero_class == HERO_CLASS_NECROPOLIS_MAGIC;
	combat_visual(battle, own.hero_unit, visual);
	summon_stack(battle, own, necropolis ? CREATURE_HORROR_DRAGON : CREATURE_BONE_DRAGON, own.hero->level(), 0, log_line);
}

ARTIFACT_SET(NecroSet) {
	events::on_combat_start(when::artifact + 10, summon_dragons);
}
