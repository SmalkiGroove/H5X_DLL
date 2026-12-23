#include "pch.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"
#include <array>

// (183) Moon Charm: revives the first friendly creature stack that dies in combat, with its starting size; it is not lost
// after the battle.

static const TriggerVisual visual = { nullptr, SPELL_ANIMATE_DEAD, nullptr };   // on the revived stack, not the hero
static const TriggerLog log_line = { "/Text/Game/Artifacts/MoonCharm/Name.txt",
	L"{target} ({value}) back from the dead." };

static PerCombat<std::array<bool, 2>> used;

static void revive(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (dead->side() != own.army || used.value[own.side] || !own.hero->has_artifact(ARTIFACT_MOON_CHARM)) return;
	std::string name = unit_name(battle.combat, dead);
	auto entry = combat_starting_army(own.side).find(name);
	if (entry == combat_starting_army(own.side).end()) return;       // summoned
	used.value[own.side] = true;
	int position[4] = { 0 };
	dead->position(position);
	writeLog(INFO, "MoonCharm: revives " + name + ", " + std::to_string(entry->second));
	ICombatUnit* revived = add_stack(battle, own.army, creature_type(dead), entry->second, position[0], position[1], name,
		false);
	if (!revived) return;
	combat_log(battle, log_line, own.hero_unit, revived, revived->count());
	combat_visual(battle, revived, visual);
}

ARTIFACT(MoonCharm) {
	events::on_stack_death(when::artifact, revive);
}
