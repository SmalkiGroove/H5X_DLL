#include "pch.h"
#include "events/Stats.h"

// Obliteration: element spells deal +30% damage

static void damage(ElementalDamage& stat) {
	if (!stat.caster->has_perk(PERK_OBLITERATION)) return;
	stat.scale(1.3f);
	notify_skill_buff(stat.notify_context, 1, PERK_OBLITERATION, 0, 0);
}

SKILL(Obliteration) {
	stats::elemental_damage.add(step::percent + 2, damage);
}
