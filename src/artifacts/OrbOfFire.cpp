#include "pch.h"
#include "types/Creatures.h"
#include "artifacts/Orbs.h"

// Orb of Fire (Orbs.h)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Artifacts/OrbOfFire/Name.txt",
	L"{source} summons {target} ({value})." };

static void summon(Battle& battle, const HeroSide& own) {
	summon_orb_elementals(battle, own, ARTIFACT_ORB_OF_FIRE, CREATURE_FIRE_ELEMENTAL, visual, log_line);
}

static void damage(ElementalDamage& stat) {
	orb_elemental_damage(stat, ELEMENT_FIRE, ARTIFACT_ORB_OF_FIRE);
}

ARTIFACT(OrbOfFire) {
	stats::elemental_damage.add(step::percent, damage);
	events::on_combat_start(when::artifact + 2, summon);
}
