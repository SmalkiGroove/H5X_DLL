#include "pch.h"
#include "events/Stats.h"

// (102) Altar of Elements Shard: element spells deal +10% damage

static void damage(ElementalDamage& stat) {
	if (!count_equipped_artifact(stat.inventory, ARTIFACT_ALTAR_OF_ELEMENTS_SHARD)) return;
	stat.scale(1.1f);
	notify_artifact_buff(stat.notify_context, 1, ARTIFACT_ALTAR_OF_ELEMENTS_SHARD, 0, 0);
}

ARTIFACT(AltarOfElementsShard) {
	stats::elemental_damage.add(step::percent + 1, damage);
}
