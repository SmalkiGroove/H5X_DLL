#include "pch.h"
#include "events/Stats.h"

// (117) Genji's Vest: 20% magic proof

static void magic_proof(SpellProof& stat) {
	if (!stat.hero->has_artifact(ARTIFACT_GENJIS_VEST)) return;
	notify_artifact_buff(stat.notified, 0, ARTIFACT_GENJIS_VEST, 0, 0);
	*stat.factor *= constf_0_8;
}

ARTIFACT(GenjisVest) {
	stats::spell_proof.add(step::percent + 2, magic_proof);
}
