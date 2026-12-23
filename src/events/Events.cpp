#include "pch.h"
#include "events/Dispatch.h"
#include <algorithm>

// The registry of the effects and their dispatch (Events.h).

static const char* registering = "";    // name of the file being registered

struct Effects {
	const char* name;
	void (*run)();
};
// Filled while the DLL loads, before the other globals are sure to exist
static std::vector<Effects>& files() {
	static std::vector<Effects> list;
	return list;
}
struct Clear {
	void (*run)(void*);
	void* state;
};
static std::vector<Clear>& clears() {
	static std::vector<Clear> list;
	return list;
}

// Handlers sorted by order, then by file name: the same on every machine
template <typename T> struct Handlers {
	struct Entry { int order; const char* file; T handler; };
	std::vector<Entry> list;

	void add(int order, T handler) {
		Entry entry = { order, registering, handler };
		auto before = [](const Entry& a, const Entry& b) {
			return a.order != b.order ? a.order < b.order : strcmp(a.file, b.file) < 0;
		};
		list.insert(std::upper_bound(list.begin(), list.end(), entry, before), entry);
	}
};

// The two kinds of a moment share one list, so that their orders compare
struct StartHandler { events::BattleHandler battle; events::HeroHandler hero; };
struct TurnHandler { events::UnitHandler unit; events::HeroUnitHandler hero; };

static Handlers<StartHandler> combat_starts;
static Handlers<TurnHandler> turns;
static Handlers<events::HeroUnitHandler> turn_ends;
static Handlers<events::HeroUnitHandler> stack_deaths;
static Handlers<events::HeroHandler> between_actions_handlers;
static Handlers<events::DiveHandler> dives;
static Handlers<events::EndCheckHandler> end_checks;
static Handlers<events::UnitSetupHandler> unit_setups;
static Handlers<events::EquipHandler> equips;

static std::map<std::string, int> starting_army[2];    // per side: 0 attacker, 1 defender

std::map<std::string, int>& combat_starting_army(int side) {
	return starting_army[side];
}

namespace events {
	Registration::Registration(const char* name, void (*effects)()) {
		files().push_back({ name, effects });
	}

	void register_effects() {
		std::string names;
		for (const Effects& file : files()) {
			registering = file.name;
			file.run();
			names += std::string(names.empty() ? "" : ", ") + file.name;
		}
		writeLog(INFO, "Effects: " + std::to_string(files().size()) + " files registered: " + names);
	}

	void on_battle_start(int order, BattleHandler handler) { combat_starts.add(order, { handler, nullptr }); }
	void on_combat_start(int order, HeroHandler handler) { combat_starts.add(order, { nullptr, handler }); }
	void on_unit_turn(int order, UnitHandler handler) { turns.add(order, { handler, nullptr }); }
	void on_turn(int order, HeroUnitHandler handler) { turns.add(order, { nullptr, handler }); }
	void on_turn_end(int order, HeroUnitHandler handler) { turn_ends.add(order, handler); }
	void on_stack_death(int order, HeroUnitHandler handler) { stack_deaths.add(order, handler); }
	void on_between_actions(int order, HeroHandler handler) { between_actions_handlers.add(order, handler); }
	void on_dive(int order, DiveHandler handler) { dives.add(order, handler); }
	void on_combat_end_check(int order, EndCheckHandler handler) { end_checks.add(order, handler); }
	void on_unit_setup(int order, UnitSetupHandler handler) { unit_setups.add(order, handler); }
	void on_equip(int order, EquipHandler handler) { equips.add(order, handler); }

	void clear_at_combat_start(void (*clear)(void*), void* state) {
		clears().push_back({ clear, state });
	}

	void fire_combat_start(Battle& battle) {
		for (const Clear& clear : clears()) clear.run(clear.state);
		for (const auto& entry : combat_starts.list) {
			if (entry.handler.battle) {
				entry.handler.battle(battle);
				continue;
			}
			HeroSide own;
			for (int side = 0; side < 2; side++) {
				if (hero_side(battle.combat, side, own)) entry.handler.hero(battle, own);
			}
		}
	}

	void fire_turn(Battle& battle, ICombatUnit* unit) {
		for (const auto& entry : turns.list) {
			if (entry.handler.unit) {
				entry.handler.unit(battle, unit);
				continue;
			}
			HeroSide own;
			if (hero_side(battle.combat, side_of(battle.combat, unit->side()), own)) entry.handler.hero(battle, own, unit);
		}
	}

	void fire_turn_end(Battle& battle, ICombatUnit* unit) {
		HeroSide own;
		for (const auto& entry : turn_ends.list) {
			if (hero_side(battle.combat, side_of(battle.combat, unit->side()), own)) entry.handler(battle, own, unit);
		}
	}

	void fire_stack_death(Battle& battle, ICombatUnit* unit) {
		if (!is_creature(unit)) return;
		HeroSide own;
		for (const auto& entry : stack_deaths.list) {
			for (int side = 0; side < 2; side++) {
				if (hero_side(battle.combat, side, own)) entry.handler(battle, own, unit);
			}
		}
	}

	void fire_between_actions(Battle& battle) {
		HeroSide own;
		for (const auto& entry : between_actions_handlers.list) {
			for (int side = 0; side < 2; side++) {
				if (hero_side(battle.combat, side, own)) entry.handler(battle, own);
			}
		}
	}

	bool fire_dive(Battle& battle, ICombatUnit* diver) {
		HeroSide own;
		for (const auto& entry : dives.list) {
			if (hero_side(battle.combat, side_of(battle.combat, diver->side()), own) && entry.handler(battle, own, diver))
				return true;
		}
		return false;
	}

	bool fire_combat_end_check(Battle& battle) {
		for (const auto& entry : end_checks.list) {
			if (entry.handler(battle)) return true;
		}
		return false;
	}

	void fire_unit_setup(ICombatUnit* unit) {
		for (const auto& entry : unit_setups.list) entry.handler(unit);
	}

	void fire_equip(IHero* hero) {
		for (const auto& entry : equips.list) entry.handler(hero);
	}
}

void Effects_init(pugi::xml_document& doc) {
	events::register_effects();
}
