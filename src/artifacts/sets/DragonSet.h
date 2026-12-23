#pragma once

#include "events/Events.h"

// The call of the Dragon set
struct DragonCall {
	int creature;       // the dragon summoned
	bool full_atb;      // 8 pieces
	bool done;          // true: the set has done something else instead, nothing is summoned
};
extern Tunable<DragonCall> dragon_set_call;
