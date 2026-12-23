#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// (84) Elemental Balance: at the start of combat, for every enemy elemental stack, the opposite element is summoned with the
// same size. The game handles the enemy's Summon Elementals spell.

static const int column_offset = 0;

static const TriggerVisual visual = { nullptr, 0, nullptr };          // summon: nothing is added
static const TriggerLog log_line = { "/Text/Game/Skills/Common/NaturalMagic/ElementalBalance/Name.txt",
	L"{source} summons {target} ({value})." };

static int opposite_elemental(int type) {
	switch (type) {
	case CREATURE_AIR_ELEMENTAL: return CREATURE_EARTH_ELEMENTAL;
	case CREATURE_EARTH_ELEMENTAL: return CREATURE_AIR_ELEMENTAL;
	case CREATURE_FIRE_ELEMENTAL: return CREATURE_WATER_ELEMENTAL;
	case CREATURE_WATER_ELEMENTAL: return CREATURE_FIRE_ELEMENTAL;
	default: return 0;
	}
}

// The elemental stacks there after the other summons are answered, those of both sides counted before either side answers
static void balance(Battle& battle) {
	struct Answer {
		HeroSide own;
		int type;
		int count;
	};
	std::vector<Answer> answers;
	for (int side = 0; side < 2; side++) {
		HeroSide own;
		ICombatArmy* enemy = battle.combat->army(1 - side);
		if (!hero_side(battle.combat, side, own) || !enemy || own.hero->skill_mastery(PERK_ELEMENTAL_BALANCE) < 1) continue;
		for (ICombatUnit* unit : creature_stacks(enemy)) {
			int type = opposite_elemental(creature_type(unit));
			if (type) answers.push_back({ own, type, unit->count() });
		}
	}
	for (const Answer& answer : answers) {
		ICombatUnit* stack = summon_stack(battle, answer.own, answer.type, answer.count, column_offset, log_line);
		if (stack) combat_visual(battle, stack, visual);
	}
}

SKILL(ElementalBalance) {
	events::on_battle_start(when::answer, balance);
}
