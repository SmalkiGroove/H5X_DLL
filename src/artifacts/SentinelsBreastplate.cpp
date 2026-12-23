#include "pch.h"
#include "events/Stats.h"

// (13) Breastplate of the Forgotten Hero: 15% magic proof

static void magic_proof(SpellProof& stat) {
	if (!stat.hero->has_artifact(ARTIFACT_SENTINELS_BREASTPLATE)) return;
	notify_artifact_buff(stat.notified, 0, ARTIFACT_SENTINELS_BREASTPLATE, 0, 0);
	*stat.factor *= constf_0_85;
}

ARTIFACT(SentinelsBreastplate) {
	stats::spell_proof.add(step::percent, magic_proof);
}
