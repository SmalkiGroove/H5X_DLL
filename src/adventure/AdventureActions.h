#pragma once

#include "structs/AdvMap.h"
#include "structs/Hero.h"
#include "types/WarMachines.h"
#include <vector>

// What effects read and do on the adventure map. Events (events/Events.h) run inside the world simulation, which every
// machine executes: change the objects directly.

// Spell schools of the spells an adventure effect teaches
enum SpellSchool {
	ANY_SCHOOL = 0,
	LIGHT_SCHOOL = 1,
	DARK_SCHOOL = 2,
	NATURAL_SCHOOL = 3,
	DESTRUCTIVE_SCHOOL = 4,
};

// Primary stats, as the game numbers them
enum PrimaryStat {
	PRIMARY_DEFENSE = 0,
	PRIMARY_ATTACK = 1,
	PRIMARY_KNOWLEDGE = 2,
	PRIMARY_SPELLPOWER = 3,
};

// Resources, as the game numbers them
enum Resource {
	RESOURCE_WOOD = 0,
	RESOURCE_ORE = 1,
	RESOURCE_MERCURY = 2,
	RESOURCE_CRYSTAL = 3,
	RESOURCE_SULFUR = 4,
	RESOURCE_GEM = 5,
	RESOURCE_GOLD = 6,
};

// Artifact classes, as Artifacts.xdb numbers them
enum ArtifactClass {
	ARTIFACT_MINOR = 0,
	ARTIFACT_MAJOR = 1,
	ARTIFACT_RELIC = 2,
};

// Bonuses lasting until the hero's next battle is over, as the game numbers them (GiveHeroBattleBonus)
enum BattleBonus {
	BONUS_LUCK = 0,
	BONUS_MORALE = 1,
	BONUS_ATTACK = 2,
	BONUS_DEFENSE = 3,
	BONUS_HITPOINTS = 4,
	BONUS_INITIATIVE = 5,
	BONUS_SPEED = 6,
};

struct CreatureGroup {
	int creature;
	int amount;
};

// Creature data by ID: tier 1 to 7, faction as the game numbers the towns, base creature of the family
int creature_tier(int creature);
int creature_faction(int creature);
int base_creature(int creature);
// The base creature of a faction (3 Haven to 10 Stronghold) and tier (1 to 7), 0 outside them
int faction_creature(int faction, int tier);
// Worn artifacts of a class, copies included
int worn_artifacts_of_class(IHero* hero, ArtifactClass artifact_class);
// Dwellings on the map the player owns (the town ones are not counted)
int owned_dwellings(IWorld* world, IPlayer* player);

bool engine_object_alive(int* object);

// What the creatures a side lost in a combat are worth: 2 to the power of the tier each
int losses_value(const CombatResultSide& side);
// The hero's faction, as the game numbers the towns
int hero_faction(IHero* hero);

// The player's heroes: those on the map, then the town garrisons
std::vector<IHero*> heroes_of(IPlayer* player);
// The player owning the hero, nullptr without one
IPlayer* owner_of(IWorld* world, IHero* hero);

// A value an effect keeps for a hero, saved with the game (a script variable of the game); 0 when never saved
int saved_value(IWorld* world, IHero* hero, const char* key);
void save_value(IWorld* world, IHero* hero, const char* key, int value);

// Whether the map is played in the mod's duel mode (its script sets the game variable "h5x:duel")
bool duel_mode(IWorld* world);

// A hero on the adventure map, as given to the event handlers
struct MapHero {
	IHero* hero;
	IWorld* world;

	int skill(int skill_id) const { return hero->skill_mastery(skill_id); }
	int level() const { return hero->level(); }
	IPlayer* player() const { return owner_of(world, hero); }
	int saved(const char* key) const { return saved_value(world, hero, key); }
	void save(const char* key, int value) const { save_value(world, hero, key, value); }

	// Adds to a primary stat for good, with the flying sign
	void add_stat(PrimaryStat stat, int amount) const;
	// Experience with the hero's bonuses, as the game gives it
	void add_experience(int amount) const { hero->gain_experience(amount, (int*)world); }
	// Mana, kept at the maximum or below unless over_max
	void add_mana(int amount, bool over_max = false) const;

	// Week number, 1 at the start
	int week() const { return world->days_passed() / 7 + 1; }
	// [0, range) from the hero's own generator, the same on every machine
	int random(int range) const;
	// For a reward per skill rank: when `mastery` is above the highest one remembered under `key`, remembers it and returns
	// the previous one, else -1
	int new_ranks(const char* key, int mastery) const;

	// The first army creature of the family of `creature` (its base creature and the upgrades), 0 without one
	int army_creature_of(int creature) const;
	int creature_count(int creature) const;
	// Creatures joining the army: they join a stack of their family, else come as `creature` in a free slot, else not at all
	void add_creatures(int creature, int amount) const;
	// Never takes the last creature of the army
	void remove_creatures(int creature, int amount) const;

	void give_war_machine(WarMachine war_machine) const;
	// Like add_creatures, but a free slot takes `creature` itself rather than joining another stack of its family
	void add_exact_creatures(int creature, int amount) const;
	// Movement points for the day, with the flying sign; a gain may go above the day's maximum
	void add_move_points(int amount) const;
	// Until the hero's next battle is over
	void give_battle_bonus(BattleBonus bonus, int value) const { hero->give_battle_bonus((int*)world, bonus, value); }
	// Creatures in the army, all stacks together
	int army_size() const;
	// A random artifact of the class among those the game can generate, with the game's message
	void give_random_artifact(ArtifactClass artifact_class) const;
	// With the game's message
	void give_artifact(int artifact, bool bound = false) const;
	// Takes one away, worn or carried
	void remove_artifact(int artifact) const;
	// Copies the hero wears or carries
	int artifact_count(int artifact) const;
	// To the hero's permanent luck, with the flying sign
	void add_luck(int amount) const;
	// To the resources of the hero's player, at once and for this time only (the daily and weekly ones go through
	// events::on_income)
	void add_resource(Resource resource, int amount) const;
	// The lowest primary attribute; on a tie the first of attack, defense, spellpower, knowledge
	PrimaryStat lowest_stat() const;
	// Levels the experience already reaches above the hero's, still to be applied
	int pending_levels() const;
	// Experience needed for one level more than it already reaches, 0 at the level cap
	int experience_for_another_level() const;
	// A caravan with these creatures leaves the hero's tile for the player's first town (it waits there without one)
	void send_caravan(const std::vector<CreatureGroup>& creatures) const;
	// Adds recruits to each town of the player that has the creature's dwelling built
	void add_town_recruits(int creature, int amount) const;
	bool knows_spell(int spell) const { return hero->knows_spell(spell); }
	// Teaches a random spell the hero doesn't know, of the school (or any) and of these circles (1 to 5). any_mastery: it
	// stays in the spellbook without the school mastery it needs.
	void teach_random_spell(SpellSchool school, int min_circle, int max_circle, bool any_mastery = false) const;
};
