#include "pch.h"
#include "types/Creatures.h"
#include "types/HeroSpecs.h"
#include "skills/Houndmasters.h"
#include "combat/CombatFeedback.h"

// Guarg. Hound Master: Houndmasters brings Hell Hounds, one more per hero level. When an enemy creature stack dies, a
// stack of Hell Hounds gets a full ATB, each stack once per combat.

static const TriggerVisual visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the hounds
static const TriggerLog rouse_line = { "/Text/Game/Heroes/Specializations/Inferno/Grawl/Name.txt",
	L"{target} smell blood." };

static PerCombat<std::vector<ICombatUnit*>> roused;

static void rouse(Battle& battle, const HeroSide& own, ICombatUnit* dead) {
	if (!own.hero->has_spec(HERO_SPEC_HOUNDS) || dead->side() == own.army || !is_creature(dead)) return;
	for (ICombatUnit* hounds : creature_stacks(own.army, CREATURE_HELL_HOUND)) {
		if (std::find(roused.value.begin(), roused.value.end(), hounds) != roused.value.end()) continue;
		roused.value.push_back(hounds);
		combat_log(battle, rouse_line, own.hero_unit, hounds);
		combat_visual(battle, hounds, visual);
		hounds->set_atb(atb_full);
		return;
	}
}

static void hell_hounds(Battle& battle, const HeroSide& own, HoundPack& pack) {
	if (!own.hero->has_spec(HERO_SPEC_HOUNDS)) return;
	pack.creature = CREATURE_HELL_HOUND;
	pack.count += own.hero->level();
}

HERO(Guarg) {
	houndmasters_pack.tune(hell_hounds);
	events::on_stack_death(when::specialization, rouse);
}
