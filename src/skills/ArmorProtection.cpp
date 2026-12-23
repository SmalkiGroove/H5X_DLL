#include "pch.h"
#include "events/Stats.h"
#include "types/Abilities.h"

// Armor Protection: the hero's creatures have Armored

static void grant(AbilityQuery& rule) {
	rule.grant_with_perk(ABILITY_ARMORED, PERK_ARMOR_PROTECTION);
}

SKILL(ArmorProtection) {
	stats::creature_ability.add(step::rule, grant);
}
