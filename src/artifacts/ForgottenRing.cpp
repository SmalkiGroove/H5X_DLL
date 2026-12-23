#include "pch.h"
#include "events/Stats.h"

// (184) Forgotten Ring: immune to Holy Word

static void immunity(HolyWordImmunity& rule) {
	rule.artifacts += count_equipped_artifact(rule.inventory, ARTIFACT_FORGOTTEN_RING);
}

ARTIFACT(ForgottenRing) {
	stats::holy_word_immunity.add(step::rule, immunity);
}
