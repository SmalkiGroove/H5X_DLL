#include "pch.h"
#include "events/Stats.h"

// (124) Black Hole: +67% resistance to every element

static void resistance(ElementalResisted& stat) {
	if (!stat.hero->has_artifact(ARTIFACT_BLACK_HOLE)) return;
	notify_artifact_buff(stat.notify_context, 0, ARTIFACT_BLACK_HOLE, 0, 0);
	*stat.resisted *= 0.33f;
}

ARTIFACT(BlackHole) {
	stats::elemental_resisted.add(step::percent, resistance);
}
