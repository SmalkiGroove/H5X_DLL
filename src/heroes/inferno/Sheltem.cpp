#include "pch.h"
#include "types/HeroSpecs.h"
#include "types/Spells.h"
#include "events/Events.h"
#include "events/Stats.h"
#include "combat/CombatFeedback.h"

// Sheltem. Bombardier: the Ballista does not take turns. On each turn of the hero it fires at a random tile next to every
// enemy creature, dealing Fireball damage around it, with a spellpower of 3 + 1 every 3 hero levels. Nathir has the same
// specialization: told apart by the class.

static const TriggerVisual visual = { nullptr, 0, nullptr };     // the Ballista's shot and the spells are enough
static const TriggerLog log_line = { "/Text/Game/Heroes/Specializations/Inferno/Sheltem/Name.txt",
	L"{source}'s ballista bombards the enemy." };

static bool shooting = false;            // the shots of the specialization are being computed

static bool bombardier(IHero* hero) {
	return hero->has_spec(HERO_SPEC_BOMBARDIER) && is_inferno(hero);
}

static void shot_spellpower(HeroSpellpower& stat) {
	if (shooting && stat.spell && get_spell_id(stat.spell) == SPELL_FIREBALL) stat.value = 3 + stat.hero->level() / 3;
}

static void hold_fire(Battle& battle, const HeroSide& own) {
	if (!bombardier(own.hero)) return;
	ICombatUnit* ballista = side_ballista(own.army);
	if (ballista && ballista->atb() > 0.0f) ballista->set_atb(0.0f);
}

// should it get a turn all the same
static void refuse_turn(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (bombardier(own.hero) && unit == side_ballista(own.army)) skip_turn(battle, unit, 0.0f);
}

// A random cell of the battlefield next to the stack: with size n it covers x-n+1..x, y-n+1..y
static bool cell_next_to(Battle& battle, ICombatUnit* unit, int& x, int& y) {
	int cell[4] = { 0 };
	unit->position(cell);
	int size = unit->size();
	int width = 0, height = 0;
	battle.combat->grid_size(&width, &height);
	std::vector<std::pair<int, int>> cells;
	for (int column = cell[0] - size; column <= cell[0] + 1; column++) {
		for (int row = cell[1] - size; row <= cell[1] + 1; row++) {
			bool covered = column > cell[0] - size && column <= cell[0] && row > cell[1] - size && row <= cell[1];
			// two columns at each end and a row at each side are off the battlefield
			if (!covered && column >= 2 && column <= width - 3 && row >= 1 && row <= height - 2) cells.push_back({ column, row });
		}
	}
	if (cells.empty()) return false;
	const std::pair<int, int>& picked = cells[battle.random((int)cells.size())];
	x = picked.first;
	y = picked.second;
	return true;
}

static void bombard(Battle& battle, const HeroSide& own, ICombatUnit* unit) {
	if (!unit->hero_interface() || !bombardier(own.hero)) return;
	ICombatUnit* ballista = side_ballista(own.army);
	std::vector<ICombatUnit*> enemies = creature_stacks(battle.combat->army(1 - own.side));
	if (!ballista || ballista->is_dead() || enemies.empty()) return;
	combat_log(battle, log_line, unit);
	combat_visual(battle, ballista, visual);
	play_animation(ballista, "rangeattack");
	shooting = true;
	for (ICombatUnit* enemy : enemies) {
		int x = 0, y = 0;
		if (!enemy->is_dead() && cell_next_to(battle, enemy, x, y)) fire_spell_at(battle, unit, SPELL_FIREBALL, x, y);
	}
	shooting = false;
}

HERO(Sheltem) {
	events::on_combat_start(when::answer, hold_fire);       // after the start of combat ATB of the Ballista
	events::on_between_actions(when::answer, hold_fire);
	events::on_turn(when::passive, refuse_turn);
	events::on_turn(when::specialization, bombard);
	stats::hero_spellpower.add(step::flat, shot_spellpower);      // after the percentages: the formula is the result
}
