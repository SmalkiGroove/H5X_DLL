#pragma once

#include "types/Spells.h"

// What each native combat trigger shows: one entry per trigger, so that each can be changed on its own
// (combat_visual, CombatFeedback.h). A new trigger gets a new entry: ask which visual it should have.
struct TriggerVisual {
	const char* sign;        // text file of the flying sign over the unit, nullptr = none
	int spell;               // spell whose visual is played on the unit, 0 = none
	const char* animation;   // animation of the unit ("happy", ...), nullptr = none
	const char* effect;      // named combat effect of the game played on the unit ("GOOD_MORALE"), nullptr = none
};

// The combat log line of a trigger: "<name>: <text>", in the colour of the source's side like the game's own lines.
// In the text: {source} = the unit that causes it, {target} = the unit it applies to, {value} = an amount or a count.
struct TriggerLog {
	const char* name;        // text file of the artifact, set or ability name
	const wchar_t* text;
};

// On the hero, unless said otherwise. The signs of artifacts and sets are their names (mod texts; the set folder is
// the set ID - 10).

// At the start of the hero's turn
static const TriggerVisual magic_stick_visual = { "/Text/Game/Artifacts/BeginnerMagicStick/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerVisual war_harness_visual = { "/Text/Game/Artifacts/RunicWarHarness/Name.txt", SPELL_SPIRIT_LINK, nullptr };
// Sentinel's Blade, when the enemy stacks are forced to attack the barrier
static const TriggerVisual sentinel_blade_visual = { "/Text/Game/Artifacts/SentinelsBlade/Name.txt", SPELL_DIVINE_VENGEANCE, nullptr };
// Haven set, when the Angel casts Encourage: the cast is enough, nothing is added
static const TriggerVisual haven_set_visual = { nullptr, 0, nullptr };

// When a unit dies
static const TriggerVisual war_axe_visual = { "/Text/Game/Artifacts/RunicWarAxe/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerVisual genji_set_visual = { "/Text/Game/Artfsets/12/Name.txt", SPELL_SPIRIT_LINK, nullptr };
static const TriggerVisual war_set_visual = { "/Text/Game/Artfsets/14/Name.txt", 0, nullptr };
static const TriggerVisual war_set_stack_visual = { nullptr, 0, nullptr, "GOOD_MORALE" };   // on each boosted stack
static const TriggerVisual moon_charm_visual = { nullptr, SPELL_ANIMATE_DEAD, nullptr };   // on the revived stack, not the hero

// Summons at the combat start (the Dragon set also on a death): the arriving stack is enough, nothing is added
static const TriggerVisual orb_of_air_visual = { nullptr, 0, nullptr };
static const TriggerVisual orb_of_earth_visual = { nullptr, 0, nullptr };
static const TriggerVisual orb_of_fire_visual = { nullptr, 0, nullptr };
static const TriggerVisual orb_of_water_visual = { nullptr, 0, nullptr };
static const TriggerVisual necro_set_visual = { nullptr, 0, nullptr };
static const TriggerVisual bestial_set_visual = { nullptr, 0, nullptr };
static const TriggerVisual dragon_set_visual = { nullptr, 0, nullptr };
static const TriggerVisual raelag_dragon_stack_visual = { nullptr, 0, "happy" };       // on Raelag's grown dragon stack

// Ballista Commander, on the commanding stack
static const TriggerVisual ballista_commander_visual = { "/Text/Game/Scripts/Combat/BallistaCommander.txt", 0, "happy" };

// Skills. The signs are their names, those of Shatter Magic with the mastery (index 0 = basic).
static const TriggerVisual shatter_magic_visual[3] = {       // on each enemy that loses mana
	{ "/Text/Game/Skills/Common/ShatterMagic/1/Name.txt", SPELL_DISPEL, nullptr },
	{ "/Text/Game/Skills/Common/ShatterMagic/2/Name.txt", SPELL_DISPEL, nullptr },
	{ "/Text/Game/Skills/Common/ShatterMagic/3/Name.txt", SPELL_DISPEL, nullptr },
};
// Haven heroes: an effect that shows an action (shot, ability, cast, dive) gets nothing on top
static const TriggerVisual siege_engineer_visual = { nullptr, 0, nullptr };              // on the ballista
static const TriggerVisual archer_commander_visual = { nullptr, 0, nullptr, "GOOD_MORALE" };      // on the Archers
static const TriggerVisual infantry_commander_visual = { nullptr, 0, nullptr };          // on the Footmen
static const TriggerVisual cavalry_commander_visual = { nullptr, 0, nullptr };
static const TriggerVisual white_knight_visual = { nullptr, 0, nullptr };
static const TriggerVisual beloved_of_the_people_visual = { nullptr, 0, nullptr, "GOOD_MORALE" }; // on the Peasants
static const TriggerVisual protector_of_elrath_visual = { nullptr, 0, nullptr };
static const TriggerVisual sky_rider_visual = { nullptr, 0, nullptr };
static const TriggerVisual rush_visual = { nullptr, 0, nullptr, "GOOD_MORALE" };        // on the boosted stack
static const TriggerVisual imbue_ballista_visual = { nullptr, 0, nullptr };             // on the ballista, every hero turn
static const TriggerVisual houndmasters_visual = { nullptr, 0, nullptr };               // summon: nothing is added
static const TriggerVisual elemental_balance_visual = { nullptr, 0, nullptr };          // summon: nothing is added

// Combat log lines, one per trigger
static const TriggerLog magic_stick_log = { "/Text/Game/Artifacts/BeginnerMagicStick/Name.txt",
	L"{source} restores {value} mana." };
static const TriggerLog war_harness_log = { "/Text/Game/Artifacts/RunicWarHarness/Name.txt",
	L"{source} restores {value} mana." };
static const TriggerLog sentinel_blade_log = { "/Text/Game/Artifacts/SentinelsBlade/Name.txt",
	L"{target} is forced to attack the Blade Barrier." };
static const TriggerLog haven_set_log = { "/Text/Game/Artfsets/1/Name.txt",
	L"Free Encourage from {source}." };
static const TriggerLog war_axe_log = { "/Text/Game/Artifacts/RunicWarAxe/Name.txt",
	L"{source} restores {value} mana." };
static const TriggerLog genji_set_log = { "/Text/Game/Artfsets/12/Name.txt",
	L"{source} gains {value} mana and acts next." };
static const TriggerLog war_set_log = { "/Text/Game/Artfsets/14/Name.txt",
	L"{source}'s low tier stacks act next." };
static const TriggerLog moon_charm_log = { "/Text/Game/Artifacts/MoonCharm/Name.txt",
	L"{target} ({value}) back from the dead." };
static const TriggerLog orb_of_air_log = { "/Text/Game/Artifacts/OrbOfAir/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog orb_of_earth_log = { "/Text/Game/Artifacts/OrbOfEarth/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog orb_of_fire_log = { "/Text/Game/Artifacts/OrbOfFire/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog orb_of_water_log = { "/Text/Game/Artifacts/OrbOfWater/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog necro_set_log = { "/Text/Game/Artfsets/4/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog bestial_set_log = { "/Text/Game/Artfsets/19/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog dragon_set_log = { "/Text/Game/Artfsets/9/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog raelag_dragon_log = { "/Text/Game/Artfsets/9/Name.txt",
	L"{source}'s {target} grow to {value}." };
static const TriggerLog ballista_commander_log = { "/Text/Game/Creatures/Creature_abilities/Aura_of_fire_vulnerability/name.txt",
	L"The ballista takes over the turn of {source}." };
static const TriggerLog rage_of_the_forest_log = { "/Text/Game/Creatures/Creature_abilities/Rage_of_the_forest/name.txt",
	L"{source} enraged from the start." };
static const TriggerLog shatter_magic_log[3] = {
	{ "/Text/Game/Skills/Common/ShatterMagic/1/Name.txt", L"{target} loses {value} mana." },
	{ "/Text/Game/Skills/Common/ShatterMagic/2/Name.txt", L"{target} loses {value} mana." },
	{ "/Text/Game/Skills/Common/ShatterMagic/3/Name.txt", L"{target} loses {value} mana." },
};
static const TriggerLog siege_engineer_log = { "/Text/Game/Heroes/Specializations/Haven/Vittorio/Name.txt",
	L"{source}'s ballista fires a salvo." };
static const TriggerLog archer_commander_log = { "/Text/Game/Heroes/Specializations/Haven/Dougal/Name.txt",
	L"{target} starts with a full ATB." };
static const TriggerLog infantry_commander_log = { "/Text/Game/Heroes/Specializations/Haven/Laszlo/Name.txt",
	L"{target} uses Warm-Up." };
static const TriggerLog cavalry_commander_log = { "/Text/Game/Heroes/Specializations/Haven/Klaus/Name.txt",
	L"{target} receives Retaliation Strike." };
static const TriggerLog white_knight_log = { "/Text/Game/Heroes/Specializations/Haven/Freyda/Name.txt",
	L"{source} casts Prayer." };
static const TriggerLog beloved_of_the_people_log = { "/Text/Game/Heroes/Specializations/Haven/Maeve/Name.txt",
	L"{target} acts right after {source}." };
static const TriggerLog protector_of_elrath_log = { "/Text/Game/Heroes/Specializations/Haven/Godric/Name.txt",
	L"{source} casts Endurance on {target}." };
static const TriggerLog sky_rider_log = { "/Text/Game/Heroes/Specializations/Haven/Gabrielle/Name.txt",
	L"{target} dives at once." };
static const TriggerLog rush_log = { "/Text/Game/Skills/Common/Training/Rush/Name.txt",
	L"{target} starts with a full ATB." };
static const TriggerLog imbue_ballista_log = { "/Text/Game/Skills/Unique/Avenger/ImbueBallista/Name.txt",
	L"{source}'s ballista is ready again." };
static const TriggerLog houndmasters_log = { "/Text/Game/Skills/Common/WarMachines/Houndmasters/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog elemental_balance_log = { "/Text/Game/Skills/Common/NaturalMagic/ElementalBalance/Name.txt",
	L"{source} summons {target} ({value})." };
static const TriggerLog guardian_angel_log = { "/Text/Game/Skills/Unique/Courage/GuardianAngel/Name.txt",
	L"An Archangel resurrects {target}." };
