#include "pch.h"
#include "types/Creatures.h"
#include "artifacts/Orbs.h"

// Orb of Earth (Orbs.h)

static const TriggerVisual visual = { nullptr, 0, nullptr };     // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Artifacts/OrbOfEarth/Name.txt",
	L"{source} summons {target} ({value})." };

static void summon(Battle& battle, const HeroSide& own) {
	summon_orb_elementals(battle, own, ARTIFACT_ORB_OF_EARTH, CREATURE_EARTH_ELEMENTAL, visual, log_line);
}

static void damage(ElementalDamage& stat) {
	orb_elemental_damage(stat, ELEMENT_EARTH, ARTIFACT_ORB_OF_EARTH);
}

ARTIFACT(OrbOfEarth) {
	stats::elemental_damage.add(step::percent, damage);
	events::on_combat_start(when::artifact + 1, summon);
}
