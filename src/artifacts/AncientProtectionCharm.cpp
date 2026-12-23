#include "pch.h"
#include "events/Stats.h"

// (174) Ancient Protection Charm: 10% magic proof (its magic resistance: patches/ModMagicDisruption.cpp)

static void magic_proof(SpellProof& stat) {
	if (!stat.hero->has_artifact(ARTIFACT_ANCIENT_PROTECTION_CHARM)) return;
	notify_artifact_buff(stat.notified, 0, ARTIFACT_ANCIENT_PROTECTION_CHARM, 0, 0);
	*stat.factor *= constf_0_9;
}

ARTIFACT(AncientProtectionCharm) {
	stats::spell_proof.add(step::percent + 1, magic_proof);
}
