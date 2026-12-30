#pragma once

#include "events/Events.h"
#include "events/Handlers.h"

// The stat calculations effects take part in: an effect file registers a function that changes the value. The game computes
// these often, for its screens too, outside of any combat action: a handler reads the game and changes the value, nothing
// else.
//
//     static void lower_attack(CreatureStat& stat) { ... stat.value = (int)(stat.value * 0.75f); }
//     ARTIFACT(OgreShield) { stats::creature_attack.add(step::percent, lower_attack); }

// Where in a calculation a change applies, lowest first; add to a value to apply after another change of the same step
namespace step {
	const int rule = 0;        // a yes / no rule, without an order
	const int percent = 100;
	const int flat = 200;
}

template <typename Query> class StatEvent {
public:
	typedef void (*Change)(Query& query);
	void add(int step, Change change) { changes.add(step, change); }
	void apply(Query& query) const {
		for (const auto& entry : changes.list) entry.handler(query);
	}
private:
	events::Handlers<Change> changes;
};

// Attack or defense of a creature in combat, when it is above 0 (the game keeps it at 0 or more afterwards)
struct CreatureStat {
	ICombatUnit* unit;
	IHero* enemy;      // the enemy hero, nullptr without one
	int value;
};

// Morale of a hero's troops from the hero's own skills and sets, added to the hero's base morale (screens included)
struct HeroStat {
	IHero* hero;
	int value;
};

// A value of a creature in combat that the enemy hero changes (only computed when there is one)
struct EnemyStat {
	IHero* enemy;
	int value;
};

// Whether a creature may roll luck, good or bad (only asked when its side has a hero)
struct LuckRoll {
	IHero* hero;       // the creature's hero
	bool allowed;
};

// A float value of the hero's creatures
struct HeroRate {
	IHero* hero;
	float value;
};

// A float value of the creatures facing the enemy hero
struct EnemyRate {
	IHero* enemy;
	float value;
};

// Maximum health added to each creature of a stack of the hero
struct HealthStat {
	IHero* hero;
	int base_health;   // of the creature
	int value;
};

struct HeroInitiative {
	ICombatHero* combat_hero;
	IHero* hero;
	float value;
};

// ---- Spells ----

// Spellpower added to the hero's for one spell by the hero's own bonuses, before the multipliers
struct SpellPowerBonus {
	ICombatHero* hero;
	int spell;              // never 0
	int spellpower;         // with the bonuses so far
	int* spellpower_slot;   // the game's copy of the value
	int* notify_context;    // the tooltip: notify_*_buff
	void add(int amount) {
		spellpower += amount;
		*spellpower_slot = spellpower;
	}
};

// The hero's final spellpower, for a spell or shown without one
struct HeroSpellpower {
	IHero* hero;
	int* spell;             // nullptr without a spell
	int value;
};

// A value of a creature in combat
struct UnitStat {
	ICombatUnit* unit;
	int value;
};

// A yes / no rule of a hero, or of a creature
struct HeroRule {
	IHero* hero;
	bool value;
};
struct UnitRule {
	ICombatUnit* unit;
	bool value;
};

// Mana cost of a hero's spell, after the vanilla modifiers
struct ManaCost {
	IHero* hero;
	int* spell;
	int cost;
	bool magister;          // the hero wears the Ring of the Magister (its vanilla halving is replaced)
};
// Reductions that keep the cost at 1 or more
inline int at_least_one(int cost) { return cost < 1 ? 1 : cost; }
// Order of the mana cost reductions
namespace mana_step {
	const int flat = 100;
	const int coat = 200;
	const int element_perk = 300;
	const int element_artifact = 400;
	const int school = 500;
}

// Part of the ATB bar the hero keeps after a cast
struct CastAtb {
	IHero* hero;
	int spell;
	float atb;
};

// Damage of an element spell of a hero
struct ElementalDamage {
	ICombatHero* caster;
	int* inventory;
	int element;
	int* notify_context;
	int* damage;
	// The game scales the damage with x87 math (extended precision, truncated): done in double with the same single
	// precision factors, so that the truncated results match
	void scale(double factor) { *damage = (int)(*damage * factor); }
};

// Part of an element spell's damage that gets through (each factor below 1 lowers the damage)
struct ElementalResisted {
	IHero* hero;            // of the target's side
	ICombatUnit* target;    // nullptr without one
	int spell;
	int* notify_context;
	float* resisted;
};

// The damage factor of a spell against the units of a hero
struct SpellProof {
	IHero* hero;            // of the target's side
	ICombatUnit* target;    // nullptr without one
	int* notified;          // unit showing the artifact buffs
	float* factor;
};

// Whether a spell is never resisted by its target (immunities still apply)
struct ResistanceBypass {
	int spell;
	ICombatUnit* caster;
	ICombatUnit* target;
	bool bypassed;
};

// The artifact that makes the units of a hero immune to a spell
struct SpellImmunity {
	int* inventory;         // of the target's hero
	int spell;
	int artifact;           // 0: none
	void by_artifact(int immune_spell, int id) {
		if (spell == immune_spell && count_equipped_artifact(inventory, id)) artifact = id;
	}
};
// Holy Word has a check of its own
struct HolyWordImmunity {
	int* inventory;         // of the target's hero
	int artifacts;          // above 0: immune
};

// ---- Damage, abilities ----

// Damage multiplier a hero brings, as attacker or as defender
struct DamageFactor {
	ICombatHero* hero;
	float value;
};
// Multiplier of all the damage a defending unit takes from attacks
struct DamageTaken {
	ICombatHero* hero;      // of the defending unit
	ICombatUnit* defender;
	float value;
};

// Whether an ability is forced on a creature or taken from it, asked before the game's own special cases
struct AbilityQuery {
	ICombatCreature* unit;
	IHero* hero;            // the creature's hero, nullptr without one
	IHero* sandro_hero;     // the hero whose Sandro's Cloak cancels mind immunity, nullptr without one
	int ability;
	bool granted;
	bool removed;           // wins over granted
	void grant_with_perk(int granted_ability, int perk) {
		if (ability == granted_ability && unit->owner() && unit->owner()->has_perk(perk)) granted = true;
	}
	void grant_with_artifact(int granted_ability, int artifact) {
		if (ability == granted_ability && hero && hero->has_artifact(artifact)) granted = true;
	}
};
// Whether a creature gets an ability, asked just before its own ability list is read
struct ListAbilityQuery {
	ICombatUnit* unit;
	int ability;
	bool granted;
};

namespace stats {
	// Primary stats of a hero, added to the game's totals: computed on every read, so nothing is saved
	extern StatEvent<HeroStat> primary_attack;           // flat
	extern StatEvent<HeroStat> primary_defense;          // flat
	extern StatEvent<HeroStat> primary_spellpower;       // flat
	extern StatEvent<HeroStat> primary_knowledge;        // flat
	extern StatEvent<CreatureStat> creature_attack;      // percent, then flat
	extern StatEvent<CreatureStat> creature_defense;     // percent, then flat
	extern StatEvent<HeroStat> hero_morale;              // flat
	extern StatEvent<EnemyStat> creature_morale;         // flat
	extern StatEvent<HeroStat> movement_type;            // rule: 0 on foot, 2 flying (Angel Wings), 4 artifact 54
	extern StatEvent<HeroStat> hero_luck;                // flat
	extern StatEvent<EnemyStat> creature_luck;           // flat
	extern StatEvent<LuckRoll> luck_roll;                // rule
	extern StatEvent<HeroStat> creature_speed;           // flat
	extern StatEvent<HealthStat> creature_health;        // flat
	extern StatEvent<HeroRate> creature_initiative;      // flat, added to the base initiative, before the percentage
	extern StatEvent<HeroStat> creature_initiative_percent;  // percent: the value is the sum of the percentages
	extern StatEvent<EnemyRate> enemy_creature_initiative;   // percent: the value is a multiplier
	extern StatEvent<HeroInitiative> hero_initiative;    // flat
	extern StatEvent<SpellPowerBonus> spell_power_bonus;     // flat
	extern StatEvent<HeroSpellpower> hero_spellpower;        // percent
	extern StatEvent<UnitStat> caster_spellpower;            // percent
	extern StatEvent<HeroRule> casters_doubled;              // rule
	extern StatEvent<ManaCost> hero_mana_cost;               // mana_step
	extern StatEvent<CastAtb> hero_cast_atb;                 // flat (the Academy set, a share of what is left, last)
	extern StatEvent<ElementalDamage> elemental_damage;      // percent (truncated each time: order matters)
	extern StatEvent<ElementalResisted> elemental_resisted;  // percent
	extern StatEvent<SpellProof> spell_proof;                // percent
	extern StatEvent<HeroRate> resisted_part;                // percent: spell penetration, the value is a multiplier
	extern StatEvent<ResistanceBypass> resistance_bypass;    // rule
	extern StatEvent<SpellImmunity> spell_immunity;          // rule
	extern StatEvent<HolyWordImmunity> holy_word_immunity;   // rule
	extern StatEvent<UnitRule> unholy_word_immunity;         // rule
	extern StatEvent<DamageFactor> melee_damage;             // percent: of the attacker's hero
	extern StatEvent<DamageFactor> ranged_damage;            // percent
	extern StatEvent<DamageFactor> melee_damage_taken;       // percent: of the defender's hero
	extern StatEvent<DamageFactor> ranged_damage_taken;      // percent
	extern StatEvent<DamageTaken> damage_taken;              // percent
	extern StatEvent<AbilityQuery> creature_ability;         // rule
	extern StatEvent<ListAbilityQuery> creature_list_ability;    // rule
	extern StatEvent<HeroStat> starting_rage;                // flat
	extern StatEvent<HeroStat> formation_sources;            // flat: extra sources of the formation bonuses
}
