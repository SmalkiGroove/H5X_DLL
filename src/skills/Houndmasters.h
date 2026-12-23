#pragma once

#include "events/Events.h"

// What Houndmasters brings
struct HoundPack {
	int creature;
	int count;     // per stack
	int stacks;
};
extern Tunable<HoundPack> houndmasters_pack;
