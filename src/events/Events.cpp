#include "pch.h"
#include "events/Dispatch.h"
#include "events/Handlers.h"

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

// The two kinds of a moment share one list, so that their orders compare
struct StartHandler { events::BattleHandler battle; events::HeroHandler hero; };
struct TurnHandler { events::UnitHandler unit; events::HeroUnitHandler hero; };

static events::Handlers<StartHandler> combat_starts;
static events::Handlers<TurnHandler> turns;
static events::Handlers<events::HeroUnitHandler> turn_ends;
static events::Handlers<events::HeroUnitHandler> stack_deaths;
static events::Handlers<events::HeroHandler> between_actions_handlers;
static events::Handlers<events::DiveHandler> dives;
static events::Handlers<events::EndCheckHandler> end_checks;
static events::Handlers<events::UnitSetupHandler> unit_setups;
static events::Handlers<events::EquipHandler> equips;
static events::Handlers<events::MapHandler> new_days;
static events::Handlers<events::MapHandler> new_weeks;
static events::Handlers<events::IncomeHandler> incomes;
static events::Handlers<events::MapHandler> level_ups;
static events::Handlers<events::MapHandler> steps;

struct SkillEntry { int skill; events::SkillHandler handler; };
static events::Handlers<SkillEntry> skill_handlers;
static events::Handlers<events::CombatEndHandler> combat_end_handlers;

static std::map<std::string, int> starting_army[2];    // per side: 0 attacker, 1 defender

std::map<std::string, int>& combat_starting_army(int side) {
	return starting_army[side];
}

namespace events {
	const char* registering_file() {
		return registering;
	}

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
	void on_new_day(int order, MapHandler handler) { new_days.add(order, handler); }
	void on_new_week(int order, MapHandler handler) { new_weeks.add(order, handler); }
	void on_income(int order, IncomeHandler handler) { incomes.add(order, handler); }
	void on_level_up(int order, MapHandler handler) { level_ups.add(order, handler); }
	void on_step(int order, MapHandler handler) { steps.add(order, handler); }
	void on_skill(int skill, int order, SkillHandler handler) { skill_handlers.add(order, { skill, handler }); }
	void on_after_combat(int order, CombatEndHandler handler) { combat_end_handlers.add(order, handler); }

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

	void fire_level_up(MapHero& hero) {
		for (const auto& entry : level_ups.list) entry.handler(hero);
	}

	void fire_step(MapHero& hero) {
		for (const auto& entry : steps.list) entry.handler(hero);
	}

	void fire_after_combat(IWorld* world, const CombatResult& result) {
		if (duel_mode(world) || result.sides[1] - result.sides[0] != 2) return;
		for (int index = 0; index < 2; index++) {
			const CombatResultSide& own = result.sides[0][index];
			if (!own.has_hero() || own.player < 1 || own.player > 8) continue;
			IPlayer* player = world->player(own.player);
			if (!engine_object_alive((int*)player)) continue;
			std::string name(own.hero_name[0], own.hero_name[1]);
			CombatEnd combat = { own, result.sides[0][1 - index], index == 0 };
			for (IHero* candidate : heroes_of(player)) {
				const char** script_name = candidate->script_name();
				if (name != std::string(script_name[0], script_name[1])) continue;
				MapHero hero = { candidate, world };
				writeLog(INFO, "Adventure: " + name + (combat.won ? " won a combat" : " lost a combat"));
				for (const auto& entry : combat_end_handlers.list) entry.handler(hero, combat);
				break;
			}
		}
	}

	void fire_new_day(IWorld* world) {
		// The duel mode has its own rules and no days
		if (duel_mode(world)) return;
		std::vector<MapHero> heroes;
		for (int id = 1; id <= 8; id++) {
			IPlayer* player = world->player(id);
			if (!engine_object_alive((int*)player) || !player->is_active()) continue;
			for (IHero* hero : heroes_of(player)) heroes.push_back({ hero, world });
		}
		bool new_week = world->days_passed() % 7 == 0;
		writeLog(INFO, "Adventure: day " + std::to_string(world->days_passed() + 1) + (new_week ? ", new week, " : ", ")
			+ std::to_string(heroes.size()) + " heroes");
		if (new_week) {
			for (MapHero& hero : heroes) {
				for (const auto& entry : new_weeks.list) entry.handler(hero);
			}
		}
		for (MapHero& hero : heroes) {
			for (const auto& entry : new_days.list) entry.handler(hero);
		}
	}

	void fire_income(IWorld* world) {
		if (duel_mode(world)) return;
		int days = world->days_passed();
		for (int id = 1; id <= 8; id++) {
			IPlayer* player = world->player(id);
			if (!engine_object_alive((int*)player) || !player->is_active()) continue;
			Income income;
			income.new_week = days > 0 && days % 7 == 0;
			for (IHero* candidate : heroes_of(player)) {
				MapHero hero = { candidate, world };
				for (const auto& entry : incomes.list) entry.handler(hero, income);
			}
			std::string list;
			for (int i = 0; i < 7; i++) list += " " + std::to_string(income.amounts[i]);
			if (list == " 0 0 0 0 0 0 0") continue;
			player->add_income(income.amounts);
			writeLog(INFO, "Adventure: income from abilities of player " + std::to_string(id) + ":" + list);
		}
	}

	void fire_skill(MapHero& hero, int skill, int mastery) {
		if (mastery <= 0) return;
		for (const auto& entry : skill_handlers.list) {
			if (entry.handler.skill == skill) entry.handler.handler(hero, mastery);
		}
	}
}

void Effects_init(pugi::xml_document& doc) {
	events::register_effects();
}
