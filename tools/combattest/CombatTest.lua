-- H5X combat test map script (built into H5X_CombatTest.h5m by build_map.py)
--
-- Starts a battle right after the map loads, so a combat mechanic can be tested without playing the
-- adventure map: the first hero of the first human player gets the army of the chosen scenario and
-- fights neutral stacks. When the battle ends (and the hero is still on the map) the scenario starts
-- again after a short pause. Do not retreat: a retreating hero leaves the map.
--
-- Choose the scenario with TEST_SCENARIO below, add your own in TestScenarios. A scenario has:
--   army          { {creature, count}, ... }   the hero's army (everything else is removed)
--   enemy         { {creature, count}, ... }   neutral stacks of the other side (up to 7)
--   war_machines  { WAR_MACHINE_*, ... }       war machines given to the hero (optional)
--   artifacts     { ARTIFACT_*, ... }          artifacts given to the hero (optional)
--   skills        { SKILL_* / PERK_*, ... }    skills or perks given to the hero (optional)
--   spells        { SPELL_*, ... }             spells taught to the hero (optional)
--   levels        number of level ups (optional)
--   stats         { {STAT_*, amount}, ... }    stat changes (optional)
-- "steps" (level ups, a loadout each) and "battles" (a battle and a loadout each) run one after the other.
-- A scenario without enemy starts no battle: the adventure map effects are tested by ending turns, the hero's values are
-- logged every day.

TEST_SCENARIO = "artifacts_days"
-- A hero brought next to the first one and used instead, "" = the player's own hero. build_map.py puts it in the reserve
-- of player 1: rebuild the map after changing it, and play player 1. (Script names: Christian, Maeve,
-- Orrin (Dougal), Laszlo, Sarge (Klaus), Axel (Freyda), GodricMP, RedHeavenHero06 (Gabrielle), Sovereign, Eruina,
-- Nadaur, Jenova, Heam, Linaas, Diraya, Vinrael, Vaniel, Arniel, Wulfstan, Hangvul2, Brand, Egil, Skeggy, Vilma, Una, Grok,
-- Deleb, Sheltem, Malustar, Agrael, Guarg, Ash, Gottai, Hero1 (Kragh), Hero7 (Haggash), Hero8 (Telsek), Hero9
-- (Kilghan), Zouleika, KujinMP, Mokka, Boss1)
TEST_HERO = ""
-- Other heroes of artifacts_days, deployed next to the first one (script names, build_map.py puts them in the reserve)
TEST_PARTNERS = { "Orrin", "Laszlo" }
TEST_BATTLES = 2              -- battles per launch: the scenario starts again until then
TEST_BATTLES_FOUGHT = 0
TEST_RESTART_DELAY = 25       -- adventure map steps (about 0.2 s each)
TEST_STEP_PAUSE = 50          -- time to close the level up windows before the next step of artifacts_levels
-- The computer players neither move nor hire heroes before this day, so that they don't attack the hero under test.
-- End turns past it to let them act (their fights go to H5.log, "Adventure: day N, combat result ...").
TEST_AI_RELEASE_DAY = 10  -- the computer players stay put until then, long enough for the adventure skills

-- the map script runs before the mod's constants (CREATURE_*, ...) are defined: build the table when needed
function TestScenarios()
	local list = {
	-- Attack / defense changes on enemy creatures: right-click the Archdevil (attack 40, defense 36 alone).
	-- stats: Ogre Shield, Ogre Club, Shackles -> attack 28, defense 25
	stats = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_OGRE_SHIELD, ARTIFACT_OGRE_CLUB, ARTIFACT_SHACKLES_OF_THE_LAST_MAN },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- spirit: Spirit 5 (the staff takes the club's slot), Ogre Shield, Shackles -> attack 22, defense 26, Sorrow and
	-- the Shackles effect on the Archdevil
	spirit = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_CURSED_RING, ARTIFACT_TUNIC_OF_CARVED_FLESH, ARTIFACT_SKULL_MASK, ARTIFACT_DEADWOOD_STAFF,
			ARTIFACT_SPIRIT_OF_OPPRESSION, ARTIFACT_OGRE_SHIELD, ARTIFACT_SHACKLES_OF_THE_LAST_MAN },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- Morale, with TEST_HERO = "Sovereign" (Despotism at start). Right-click the hero and the Archdevil.
	-- morale: Motivation, Last Stand, Spirit of Oppression, Rod of Torment -> hero +1, Archdevil -4
	morale = {
		army = { {CREATURE_MARKSMAN, 30} },
		skills = { SKILL_LEADERSHIP, SKILL_LEADERSHIP, PERK_MOTIVATION, PERK_LAST_STAND },
		artifacts = { ARTIFACT_SPIRIT_OF_OPPRESSION, ARTIFACT_ROD_OF_TORMENT },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- orcs: Orcs 6 (Cape +1), Motivation, Last Stand, Intimidating Voice -> hero +4, Archdevil -2
	orcs = {
		army = { {CREATURE_MARKSMAN, 30} },
		skills = { SKILL_LEADERSHIP, SKILL_LEADERSHIP, PERK_MOTIVATION, PERK_LAST_STAND, SKILL_VOICE,
			PERK_INTIMIDATING_VOICE },
		artifacts = { ARTIFACT_BARBARIAN_HELMET, ARTIFACT_BARBARIAN_CAPE, ARTIFACT_COLLAR_OF_PRIMAL_RAGE,
			ARTIFACT_BARBARIAN_CUIRASS, ARTIFACT_OGRE_CLUB, ARTIFACT_OGRE_SHIELD },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- Luck, with TEST_HERO = "Eruina". Right-click the hero and the enemy stack.
	-- luck: Precision, Cursed Ring, Spirit of Oppression, Cloak of Darkness -> hero +2 (+3 with her own start bonus),
	-- Archdevil -4
	luck = {
		army = { {CREATURE_MARKSMAN, 30} },
		skills = { SKILL_OFFENCE, PERK_PRECISION },
		artifacts = { ARTIFACT_CURSED_RING, ARTIFACT_SPIRIT_OF_OPPRESSION, ARTIFACT_CLOAK_OF_DARKNESS },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- inferno: Inferno 6 -> Archdevil -5 (the lowest)
	inferno = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_RING_OF_THE_BROKEN_WILL, ARTIFACT_HELM_OF_CHAOS, ARTIFACT_RING_OF_THE_SHADOWBRAND,
			ARTIFACT_OBSIDIAN_ARMOR, ARTIFACT_SHACKLES_OF_THE_LAST_MAN, ARTIFACT_WILL_OF_URGASH },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- dragonsbane: Cursed Dices + Eruina -> Skeletons -3; the hero's creatures never strike lucky despite +5 luck
	dragonsbane = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_DRAGONSBANE, ARTIFACT_CURSED_DICES },
		stats = { {STAT_LUCK, 5} },
		enemy = { {CREATURE_SKELETON, 400} },
	},
	-- Creature card. Harpy Boots, Regal Armour, Ring of Strength, Justicar Sword, Skull Mask:
	-- Footman speed 5 (4), health 25 (20), initiative 11.5 (9); Archdevil initiative about 10.1 (11)
	creature = {
		army = { {CREATURE_FOOTMAN, 30} },
		artifacts = { ARTIFACT_HARPY_BOOTS, ARTIFACT_REGAL_ARMOUR, ARTIFACT_RING_OF_STRENGTH,
			ARTIFACT_CELESTIAL_JUSTICAR_SWORD, ARTIFACT_SKULL_MASK },
		enemy = { {CREATURE_ARCHDEVIL, 1} },
	},
	-- Marksman (ability Ballista Commander) next to the ballista: watch H5.log for "BallistaCommander:"
	ballista = {
		army = { {CREATURE_MARKSMAN, 40} },
		war_machines = { WAR_MACHINE_BALLISTA },
		enemy = { {CREATURE_SKELETON, 80}, {CREATURE_WALKING_DEAD, 40} },
	},
	-- Anger Treant (ability Rage of the Forest): attack up, defense halved, initiative, no entangle
	treant = {
		army = { {CREATURE_ANGER_TREANT, 6} },
		enemy = { {CREATURE_SKELETON, 80}, {CREATURE_WALKING_DEAD, 40} },
	},
	-- both abilities, plus a plain stack to compare
	both = {
		army = { {CREATURE_MARKSMAN, 40}, {CREATURE_ANGER_TREANT, 6}, {CREATURE_FOOTMAN, 30} },
		war_machines = { WAR_MACHINE_BALLISTA },
		enemy = { {CREATURE_SKELETON, 80}, {CREATURE_WALKING_DEAD, 40}, {CREATURE_GOBLIN, 60} },
	},
	-- Artifact effects: small enemy stacks die fast, H5.log "MoonCharm: ...", "SentinelsBlade: ..."
	-- Genji 4: each enemy stack killed gives the hero +50 mana and the next turn
	genji = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_GENJIS_HAT, ARTIFACT_GENJIS_VEST, ARTIFACT_GENJIS_SANDALS, ARTIFACT_GENJIS_SILKSWORD },
		spells = { SPELL_MAGIC_ARROW },
		stats = { {STAT_KNOWLEDGE, 10}, {STAT_SPELL_POWER, 10} },
		enemy = { {CREATURE_GOBLIN, 3}, {CREATURE_SKELETON, 3}, {CREATURE_WALKING_DEAD, 3}, {CREATURE_SKELETON, 150} },
	},
	-- War 4: each enemy stack killed lets the tier 1-3 stacks act next. Harness: +5% max mana per hero turn
	war = {
		army = { {CREATURE_MARKSMAN, 30}, {CREATURE_FOOTMAN, 20}, {CREATURE_PEASANT, 50} },
		artifacts = { ARTIFACT_WAR_DRUMS, ARTIFACT_NECKLACE_OF_VICTORY, ARTIFACT_WAR_BANNER, ARTIFACT_WAR_HORN,
			ARTIFACT_RUNIC_WAR_HARNESS },
		spells = { SPELL_MAGIC_ARROW },
		stats = { {STAT_KNOWLEDGE, 10}, {STAT_SPELL_POWER, 10} },
		enemy = { {CREATURE_GOBLIN, 3}, {CREATURE_SKELETON, 3}, {CREATURE_WALKING_DEAD, 3}, {CREATURE_SKELETON, 150} },
	},
	-- Summons at the combat start: the four orbs, Necro 4 and Bestial 4 (their slots don't overlap)
	summon = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_ORB_OF_AIR, ARTIFACT_ORB_OF_EARTH, ARTIFACT_ORB_OF_FIRE, ARTIFACT_ORB_OF_WATER,
			ARTIFACT_STAFF_OF_THE_NETHERWORLD, ARTIFACT_HELM_OF_THE_LICH, ARTIFACT_DEATH_KNIGHT_BOOTS,
			ARTIFACT_RING_OF_THE_UNREPENTANT, ARTIFACT_NECKLACE_OF_THE_EAGLE, ARTIFACT_SHIELD_OF_THE_WOLF,
			ARTIFACT_CUIRASS_OF_THE_STAG, ARTIFACT_WRAPS_OF_THE_OWL },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_SKELETON, 150} },
	},
	-- Moon Charm and Dragon 4: let the peasants die (they come back), Dragon 4 answers the first death of either side
	moon = {
		army = { {CREATURE_PEASANT, 30}, {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_MOON_CHARM, ARTIFACT_DRAGON_SCALE_ARMOR, ARTIFACT_DRAGON_SCALE_SHIELD,
			ARTIFACT_DRAGON_BONE_GRAVES, ARTIFACT_DRAGON_TALON_CROWN },
		levels = 4,
		enemy = { {CREATURE_SKELETON, 200}, {CREATURE_WALKING_DEAD, 60} },
	},
	-- Dragon 8: the Legendary Dragon comes at the combat start with 100% ATB
	dragon = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_DRAGON_SCALE_ARMOR, ARTIFACT_DRAGON_SCALE_SHIELD, ARTIFACT_DRAGON_BONE_GRAVES,
			ARTIFACT_DRAGON_WING_MANTLE, ARTIFACT_DRAGON_TEETH_NECKLACE, ARTIFACT_DRAGON_TALON_CROWN,
			ARTIFACT_DRAGON_EYE_RING, ARTIFACT_DRAGON_FLAME_TONGUE },
		levels = 4,
		enemy = { {CREATURE_SKELETON, 150} },
	},
	-- Sentinel's Blade and Haven 4 (pick Haven for player 1 in the map setup): the Angels cast Encourage at their
	-- turn; cast Blade Barrier next to enemy stacks, they attack it at the next turn
	sentinel = {
		army = { {CREATURE_ANGEL, 5}, {CREATURE_FOOTMAN, 40}, {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_SENTINELS_BLADE, ARTIFACT_SENTINELS_BREASTPLATE, ARTIFACT_SENTINELS_HELM,
			ARTIFACT_SENTINELS_BOOTS },
		stats = { {STAT_KNOWLEDGE, 10}, {STAT_SPELL_POWER, 10} },    -- Blade Barrier comes from the Blade
		enemy = { {CREATURE_SKELETON, 150}, {CREATURE_WALKING_DEAD, 60}, {CREATURE_GOBLIN, 100} },
	},
	-- War Axe: +25% of the missing mana per enemy stack killed
	axe = {
		army = { {CREATURE_MARKSMAN, 30} },
		artifacts = { ARTIFACT_RUNIC_WAR_AXE },
		spells = { SPELL_MAGIC_ARROW },
		stats = { {STAT_KNOWLEDGE, 10}, {STAT_SPELL_POWER, 10} },
		enemy = { {CREATURE_GOBLIN, 3}, {CREATURE_SKELETON, 3}, {CREATURE_WALKING_DEAD, 3}, {CREATURE_SKELETON, 150} },
	},
	-- Skill effects, H5.log "GuardianAngel: ...", "CombatActions: ...". Shatter Magic, Houndmasters, Rush and Elemental Balance: the
	-- enemy elementals are matched, the elementals and druids lose mana. Check the "skill" lines of the game console
	-- for a skill the hero's class could not take.
	skills = {
		army = { {CREATURE_MARKSMAN, 30}, {CREATURE_FOOTMAN, 30} },
		skills = { SKILL_WARFARE, PERK_HOUNDMASTERS, SKILL_TRAINING, PERK_RUSH, SKILL_NATURAL_MAGIC,
			PERK_ELEMENTAL_BALANCE, SKILL_SHATTER_MAGIC },
		levels = 4,
		enemy = { {CREATURE_AIR_ELEMENTAL, 5}, {CREATURE_FIRE_ELEMENTAL, 5}, {CREATURE_DRUID_ELDER, 15},
			{CREATURE_SKELETON, 100} },
	},
	-- Imbue Ballista (pick Preserve for player 1): each hero turn gives the ballista the next turn
	imbue = {
		army = { {CREATURE_FOOTMAN, 40} },
		war_machines = { WAR_MACHINE_BALLISTA },
		skills = { SKILL_AVENGER, PERK_IMBUE_BALLISTA },
		enemy = { {CREATURE_SKELETON, 150}, {CREATURE_WALKING_DEAD, 60} },
	},
	-- Guardian Angel (pick Haven for player 1): win after losing creatures, the Archangel brings some back
	angel = {
		army = { {CREATURE_PEASANT, 20}, {CREATURE_FOOTMAN, 30}, {CREATURE_MARKSMAN, 30} },
		skills = { SKILL_COURAGE, PERK_GUARDIAN_ANGEL },
		enemy = { {CREATURE_SKELETON, 100}, {CREATURE_WALKING_DEAD, 40} },
	},
	-- Preserve hero specializations (pick Preserve for player 1): set TEST_HERO. Nadaur: Righteous Might, a full ATB per
	-- enemy stack killed; Jenova: no attack before the combat; Heam: a shot; Linaas: the back row stays; Diraya: two hives,
	-- mana between hero and Sprites; Vinrael: Mass Haste; Vaniel: Druids of the Council (check the Druid count after the
	-- battle); Arniel: let the single Wolf die.
	preserve = {
		army = { {CREATURE_WOOD_ELF, 30}, {CREATURE_DRUID, 8}, {CREATURE_DRUID, 15}, {CREATURE_SPRITE, 40},
			{CREATURE_WOLF, 1}, {CREATURE_WOLF, 15}, {CREATURE_WOLF, 15} },
		levels = 4,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_SKELETON, 5}, {CREATURE_SKELETON_ARCHER, 60}, {CREATURE_SKELETON, 100} },
	},
	-- Fortress hero specializations (pick Fortress for player 1): set TEST_HERO. Wulfstan: the Ballista acts first;
	-- Hangvul2: Flame Lords and Thunder Thanes strike at the start; Brand: a line of Fire Wall; Egil: Rune Priests act
	-- first; Skeggy: Coordination on the large Axe Fighters stack only (more than 26 + hero level); Vilma: dwarves
	-- defend after each action, even after a Wait; Una: Earth Shatter at each hero turn (2 areas from level 10).
	fortress = {
		army = { {CREATURE_AXE_FIGHTER, 80}, {CREATURE_AXE_THROWER, 10}, {CREATURE_WARLORD, 3},
			{CREATURE_THUNDER_THANE, 3}, {CREATURE_RUNE_MAGE, 6} },
		war_machines = { WAR_MACHINE_BALLISTA },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_SKELETON, 150}, {CREATURE_SKELETON_ARCHER, 60}, {CREATURE_WALKING_DEAD, 80} },
	},
	-- Academy hero specializations (pick Academy for player 1): set TEST_HERO. Davius: Warm-Up on both Rakshasa stacks;
	-- Nur: 1 Arcane Crystal per 8 mana near the enemies; Cyrus: the Mages cast at the start; Zehir: elementals; Havez: a
	-- Gremlin shot at each hero turn, never the same stack twice in a row; Astral (Nathir): the Ballista is next after the
	-- hero; Rissa: every ATB randomized, then a skipped turn.
	academy = {
		army = { {CREATURE_GREMLIN, 40}, {CREATURE_MASTER_GREMLIN, 30}, {CREATURE_GREMLIN_SABOTEUR, 20}, {CREATURE_MAGI, 8},
			{CREATURE_ARCH_MAGI, 6}, {CREATURE_RAKSHASA, 3}, {CREATURE_RAKSHASA_RUKH, 3} },
		war_machines = { WAR_MACHINE_BALLISTA },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_SKELETON, 150}, {CREATURE_SKELETON_ARCHER, 60}, {CREATURE_WALKING_DEAD, 80} },
	},
	-- Dungeon hero specializations (pick Dungeon for player 1): set TEST_HERO. Ohtarig (Vayshan): the Scouts start with a
	-- full ATB; Darkstorm: fights on the field, his fall loses the combat; Sylsai: Berserk at the start, dead enemy stacks
	-- rise (the small Peasant stack); Kelodin (Shadya): Slow and Confusion at the start; Ferigl (Sorgal): Hydras after a
	-- Riders turn, sometimes; Eruina: Shadow Witches refill their mana, sometimes. Living enemies: the undead ignore mind spells.
	dungeon = {
		army = { {CREATURE_SCOUT, 60}, {CREATURE_ASSASSIN, 20}, {CREATURE_RIDER, 12}, {CREATURE_HYDRA, 4},
			{CREATURE_CHAOS_HYDRA, 3}, {CREATURE_MATRON, 6}, {CREATURE_MATRIARCH, 5} },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_PEASANT, 5}, {CREATURE_ARCHER, 60}, {CREATURE_FOOTMAN, 60}, {CREATURE_PEASANT, 200} },
	},
	-- Necropolis hero specializations (pick Necropolis for player 1): set TEST_HERO. Pelt (Vladimir): strikes down an enemy
	-- Skeleton at the start; Gles (Kaspar): the tent spreads the plague, mana comes back on hero turns; Thant: Mass
	-- Weakness; Archilus: the Avatar of Death, Sorrow when it dies; Nemor (Deirdre): Banshee Howl, sometimes (2% per
	-- level); Straker (Orson): Zombie packs; OrnellaNecro: Ice Bolt each hero turn; Sandro: dead enemy stacks rise.
	necropolis = {
		army = { {CREATURE_SKELETON, 80}, {CREATURE_WALKING_DEAD, 40}, {CREATURE_LICH, 6} },
		war_machines = { WAR_MACHINE_FIRST_AID_TENT },
		skills = { SKILL_DARK_MAGIC, PERK_PLAGUE_TENT },
		spells = { SPELL_CURSE },      -- something to spend mana on (Kaspar gets it back)
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_PEASANT, 5}, {CREATURE_ARCHER, 60}, {CREATURE_FOOTMAN, 60}, {CREATURE_PEASANT, 200} },
	},
	-- Inferno hero specializations (pick Inferno for player 1): set TEST_HERO. Grok: full ATB at the start; Deleb: Land
	-- Mines at the start, Earth Elementals each hero turn; Sovereign (Khabeleth): every Inferno stack gates at the start;
	-- Sheltem: the Ballista never acts, Fireballs next to every enemy each hero turn; Malustar: Inferno stacks explode when
	-- their turn starts; Agrael: a Fireball on the first 3 hero turns, half the ATB kept; Guarg: Hell Hounds get a full ATB
	-- when an enemy stack dies (the Peasant stack); Ash: full ATB when a friendly stack dies (the Familiar).
	inferno_heroes = {
		army = { {CREATURE_FAMILIAR, 1}, {CREATURE_DEMON, 40}, {CREATURE_HELL_HOUND, 25}, {CREATURE_CERBERI, 20},
			{CREATURE_SUCCUBUS, 10}, {CREATURE_NIGHTMARE, 6}, {CREATURE_PIT_FIEND, 3} },
		war_machines = { WAR_MACHINE_BALLISTA },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_PEASANT, 5}, {CREATURE_ARCHER, 60}, {CREATURE_FOOTMAN, 60}, {CREATURE_PEASANT, 200} },
	},
	-- Stronghold hero specializations (pick Stronghold for player 1): set TEST_HERO. Gottai: Battlecry at the start;
	-- Hero9 (Kilghan): new Goblins each hero turn (13 with this army); Hero8 (Telsek): Call of Blood on both Orc stacks;
	-- Hero7 (Haggash): full ATB when a stack gains a rage level; Hero1 (Kragh): Rallying Cry each hero turn; Zouleika: the
	-- tent is next after the hero; KujinMP: mana on hero and Shaman turns; Mokka: a Lightning Bolt each hero turn, for its
	-- mana cost. Hero2 (Urghat) needs an enemy hero: not testable here.
	stronghold = {
		army = { {CREATURE_GOBLIN, 100}, {CREATURE_GOBLIN_TRAPPER, 30}, {CREATURE_ORC_WARRIOR, 25}, {CREATURE_ORC_SLAYER, 15},
			{CREATURE_SHAMAN, 8}, {CREATURE_ORCCHIEF_BUTCHER, 5}, {CREATURE_CYCLOP, 2} },
		war_machines = { WAR_MACHINE_FIRST_AID_TENT },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_PEASANT, 5}, {CREATURE_ARCHER, 60}, {CREATURE_FOOTMAN, 60}, {CREATURE_PEASANT, 200} },
	},
	-- boss: TEST_HERO = "Boss1", a benediction on every dragon stack at each hero turn
	boss = {
		army = { {CREATURE_BONE_DRAGON, 4}, {CREATURE_GREEN_DRAGON, 3}, {CREATURE_BLACK_DRAGON, 2}, {CREATURE_MAGMA_DRAGON, 2},
			{CREATURE_PEASANT, 50} },
		levels = 9,
		stats = { {STAT_KNOWLEDGE, 10} },
		enemy = { {CREATURE_ARCHER, 200}, {CREATURE_FOOTMAN, 200}, {CREATURE_PEASANT, 500} },
	},
	-- Haven hero specializations, H5.log lines start with the hero ("Vittorio: ..."): set TEST_HERO, the army has a stack for each of them
	haven = {
		army = { {CREATURE_PEASANT, 100}, {CREATURE_ARCHER, 40}, {CREATURE_FOOTMAN, 30}, {CREATURE_GRIFFIN, 15},
			{CREATURE_CAVALIER, 6} },
		war_machines = { WAR_MACHINE_BALLISTA },
		levels = 10,
		enemy = { {CREATURE_SKELETON, 150}, {CREATURE_WALKING_DEAD, 80}, {CREATURE_GOBLIN, 100} },
	},
	-- Adventure map skills, no battle. TEST_HERO = "" (or "Ranleth" with Dungeon: more Knowledge from Learning and
	-- Intelligence). Level up to 9 after the skills: +1 Knowledge (Learning) and +1 Attack (Offense) from the level.
	-- End turns: ore +1 each day (Geology); day 8: Reinforcement +1 Attack and Defense, Empiricism 500 + 5% experience,
	-- Governance 1000 gold and 1 faction resource.
	-- Also save, load and end turns again: nothing must be granted twice.
	adventure = {
		army = { {CREATURE_PEASANT, 10} },
		skills = { SKILL_LEARNING, PERK_INTELLIGENCE, SKILL_OFFENCE, SKILL_COMBAT, PERK_REINFORCEMENT, PERK_EMPIRICISM,
			SKILL_GOVERNANCE, PERK_GEOLOGY },
		levels_after = 9,
	},
	-- Second batch: at the start a random spell per magic school rank, a Ballista and a First Aid Tent; a spell from
	-- Spiritism and one every two levels; +10 mana each day; day 8: 12 Fire Elementals join.
	adventure_magic = {
		army = { {CREATURE_PEASANT, 10} },
		skills = { SKILL_DESTRUCTIVE_MAGIC, PERK_DESTRUCTION_LEARNING, SKILL_WARFARE, PERK_BALLISTICS, PERK_ANATOMY,
			SKILL_NATURAL_MAGIC, PERK_WARRIORS_OF_THE_MAGMA, SKILL_SPIRITISM },
		levels_after = 6,
	},
	-- After-combat skills, the battle restarts after each fight (H5.log "Adventure: <hero> won a combat").
	-- Leadership: about 30% of the Skeletons leave in a caravan (15% doubled by Charisma). War Path and Onslaught:
	-- next battle bonuses (right-click the hero), 500 movement after the first win of the day. Spoils of War: a minor
	-- artifact at the 10th victory. Tale Tellers needs a second hero.
	after_combat = {
		army = { {CREATURE_PEASANT, 200}, {CREATURE_ARCHER, 20} },
		skills = { SKILL_LEADERSHIP, SKILL_LEADERSHIP, PERK_CHARISMA, PERK_TALETELLERS, SKILL_LOGISTICS,
			SKILL_LOGISTICS, PERK_SPOILS_OF_WAR, PERK_WAR_PATH, SKILL_TRAINING, PERK_ONSLAUGHT },
		enemy = { {CREATURE_SKELETON, 100} },
	},
	-- Despotism, pick Haven for player 1 (War Policy: Peasant recruits in the town, with their dwelling built): Devotion
	-- gives experience for the losses, Battle Wrath +2 Attack and Initiative next battle, Despotism a bonus on the highest
	-- attribute.
	despotism = {
		army = { {CREATURE_PEASANT, 1500} },
		skills = { SKILL_DESPOTISM, SKILL_DESPOTISM, PERK_DEVOTION, PERK_BATTLE_WRATH, PERK_WAR_POLICY },
		enemy = { {CREATURE_SKELETON, 300}, {CREATURE_WALKING_DEAD, 100} },
		haven_dwelling = not nil,      -- build the Peasant dwelling in the player's town and log its recruits
	},
	-- Artifacts and sets that act at a level up, pick any faction. Runs by itself: close the level up windows as they
	-- come, one step per set, H5.log / game console "[CombatTest] --- <step>". Ends with the Archangel set worn.
	artifacts_levels = {
		army = { {CREATURE_PEASANT, 10} },
		skills = { SKILL_DESTRUCTIVE_MAGIC, SKILL_DESTRUCTIVE_MAGIC, SKILL_DESTRUCTIVE_MAGIC },
		steps = {
			-- +2 Spellpower and Knowledge, +1 Attack and Defense (one expert school), a new spell (the Helm), and from the
			-- two Blood Crystals +500 movement and +20 mana over the maximums
			{ name = "Warmage set and two Blood Crystals", levels = 1, artifacts = { ARTIFACT_HELM_OF_THE_WARMAGE,
				ARTIFACT_BOOTS_OF_INTERFERENCE, ARTIFACT_PENDANT_OF_CONFLUX, ARTIFACT_RUNIC_WAR_AXE,
				ARTIFACT_RUNIC_WAR_HARNESS, ARTIFACT_BLOOD_CRYSTAL, ARTIFACT_BLOOD_CRYSTAL } },
			-- creatures of the hero's faction join: 10, 8, 6, 4, 2 for tiers 1 to 5 (first month)
			{ name = "Eldena set", levels = 1, artifacts = { ARTIFACT_ELDENAS_RED_SCARF, ARTIFACT_ELDENAS_RED_COAT,
				ARTIFACT_ELDENAS_CIRCLET } },
			-- +2 Attack, Defense and Morale until the next battle
			{ name = "Sentinel's Helm", levels = 1, artifacts = { ARTIFACT_SENTINELS_HELM } },
			-- one level asked, two gained
			{ name = "Moon set", levels = 1, artifacts = { ARTIFACT_MOONBLADE, ARTIFACT_MOONLIGHT_BAND,
				ARTIFACT_MOON_CHARM, ARTIFACT_MOONLIGHT_COAT } },
			-- +2 to the lowest attribute, on top of the level's own
			{ name = "Enlightenment set", levels = 1, artifacts = { ARTIFACT_TURBAN_OF_ENLIGHTMENT,
				ARTIFACT_SCALE_MAIL_OF_ENLIGHTMENT, ARTIFACT_STAFF_OF_THE_LYRE, ARTIFACT_PENDANT_OF_THE_LYRE } },
			-- +10 to the four attributes, Luck and Morale, and flight: try to walk over water or mountains
			{ name = "Archangel set", artifacts = { ARTIFACT_CELESTIAL_JUSTICAR_SWORD, ARTIFACT_CELESTIAL_JUSTICAR_HELMET,
				ARTIFACT_CELESTIAL_JUSTICAR_SHIELD, ARTIFACT_ELRATHS_UNITY, ARTIFACT_CELESTIAL_JUSTICAR_ARMOR } },
		},
	},
	-- Artifacts and sets that act after a victory, pick any faction: one battle per step, each with its own loadout.
	-- Fight them out (auto combat is fine), then read "after combat" in H5.log / game console.
	artifacts_battles = {
		battles = {
			-- half of the dead come back; movement and experience of a tenth of the enemy's value; 4% of it in gold;
			-- +1 mana per creature lost (mana starts empty); +1 Luck for good (20th victory of the Fortune Band)
			{ name = "Saint set, Death Knight Boots, Viking Hatchet, Ring of the Unrepentant",
				army = { {CREATURE_PEASANT, 300}, {CREATURE_ANGEL, 20} },
				enemy = { {CREATURE_ARCHER, 100}, {CREATURE_FOOTMAN, 300} },
				artifacts = { ARTIFACT_FORTUNE_BAND_OF_THE_SAINT, ARTIFACT_ANKH_OF_THE_SAINT, ARTIFACT_CLOAK_OF_THE_SAINT,
					ARTIFACT_CODEX_OF_THE_SAINT, ARTIFACT_DEATH_KNIGHT_BOOTS, ARTIFACT_VIKING_HATCHET,
					ARTIFACT_RING_OF_THE_UNREPENTANT },
				saved = { fortune_band = 19 }, mana = -1000 },
			-- a random minor artifact, a little wood and ore, one or two random bonuses until the next battle
			{ name = "Vizir set, Viking Shield",
				army = { {CREATURE_ARCHER, 3000} },
				enemy = { {CREATURE_FOOTMAN, 600} },
				artifacts = { ARTIFACT_REGAL_ARMOUR, ARTIFACT_VIZIRS_CAP, ARTIFACT_VIZIRS_SCIMITAR, ARTIFACT_PALACE_SHOES,
					ARTIFACT_VIKING_SHIELD } },
			-- no loss: +2 Morale and 500 movement (Boots), +2 Attack and Defense (Haven set), +1 to the lowest attribute
			-- (Staff), 1000 + 1% experience (Pendant)
			{ name = "Haven set, Sentinel's Boots, Staff and Pendant of the Lyre",
				army = { {CREATURE_ARCHER, 5000} },
				enemy = { {CREATURE_FOOTMAN, 600} },
				artifacts = { ARTIFACT_SENTINELS_HELM, ARTIFACT_SENTINELS_BOOTS, ARTIFACT_SENTINELS_BREASTPLATE,
					ARTIFACT_SENTINELS_BRACER, ARTIFACT_STAFF_OF_THE_LYRE, ARTIFACT_PENDANT_OF_THE_LYRE },
				saved = { staff_lyre = 3, pendant_lyre = 3 } },
			-- kill the small stacks first: each gives mana over the maximum, turned into experience after the victory
			{ name = "Genji set",
				army = { {CREATURE_MARKSMAN, 30} },
				enemy = { {CREATURE_GOBLIN, 3}, {CREATURE_SKELETON, 3}, {CREATURE_WALKING_DEAD, 3}, {CREATURE_SKELETON, 150} },
				artifacts = { ARTIFACT_GENJIS_HAT, ARTIFACT_GENJIS_VEST, ARTIFACT_GENJIS_SANDALS, ARTIFACT_GENJIS_SILKSWORD },
				spells = { SPELL_MAGIC_ARROW }, stats = { {STAT_KNOWLEDGE, 10}, {STAT_SPELL_POWER, 10} }, full_mana = not nil },
		},
	},
	-- Daily and weekly artifacts, pick Dungeon for player 1. Three heroes (TEST_PARTNERS), end turns up to day 9.
	-- Christian and the others below are the player's hero and the two partners.
	--   player's hero: Robe (experience each day, half of it to the partners), Sacred Seed, two Blood Crystals, Vizir's Cap
	--     (day 8: +1000 gold for the two map dwellings) and Scimitar (+10 Scouts and Witches), Boots of the Swift Journey:
	--     walk until no movement is left: +1000 comes back; walk it all again: the script levels the hero up, the
	--     Backpack and the Crystals restore the movement
	--   first partner: Fortune Pickaxe, Magister's Sandals (+1 Knowledge on day 8), two Endless Pouches (one Sack on day 2)
	--   second partner: Dwarven Smithy Hammer (+3 Attack and Defense from day 2), Horn of Plenty (1 day in 11)
	artifacts_days = {
		army = { {CREATURE_PEASANT, 10} },
		artifacts = { ARTIFACT_ROBE_OF_THE_MAGISTER, ARTIFACT_VIZIRS_CAP, ARTIFACT_VIZIRS_SCIMITAR,
			ARTIFACT_BOOTS_OF_THE_SWIFT_JOURNEY, ARTIFACT_BACKPACK_OF_THE_OPEN_ROAD, ARTIFACT_SACRED_SEED,
			ARTIFACT_BLOOD_CRYSTAL, ARTIFACT_BLOOD_CRYSTAL },
		partners = {
			{ ARTIFACT_FORTUNE_PICKAXE, ARTIFACT_MAGISTERS_SANDALS, ARTIFACT_ENDLESS_POUCH_OF_GOLD,
				ARTIFACT_ENDLESS_POUCH_OF_GOLD },
			{ ARTIFACT_DWARVEN_SMITHY_HAMMER, ARTIFACT_HORN_OF_PLENTY },
		},
		dungeon_dwellings = not nil,
		level_when_tired = not nil,
	},
}
	-- the two battles of artifacts_battles whose effects count victories (Fortune Band, Staff and Pendant of the Lyre)
	list.artifacts_counters = { battles = { list.artifacts_battles.battles[1], list.artifacts_battles.battles[3] } }
	return list
end

function TestLog(text)
	print("[CombatTest] "..text)
end

-- enable = nil holds the computer players still, not nil lets them act again
function TestSetAI(enable)
	for player = 1,8 do
		if not IsHumanPlayer(player) then
			for i,hero in GetPlayerHeroes(player) do EnableHeroAI(hero, enable) end
			for i,town in GetObjectNamesByType("TOWN") do
				if GetObjectOwner(town) == player then EnableAIHeroHiring(player, town, enable) end
			end
		end
	end
end

function TestFindHero()
	for player = 1,8 do
		if IsHumanPlayer(player) then
			for i,hero in GetPlayerHeroes(player) do return hero end
		end
	end
	return nil
end

-- A reserve hero on the map, deployed next to the given hero the first time; nil when it cannot be
function TestDeploy(name, near)
	local x, y, z = GetObjectPosition(near)
	local offsets = { {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {2, 0}, {-2, 0}, {0, 2}, {0, -2}, {1, 1}, {-1, -1} }
	for i = 1,TestCount(offsets) do
		if IsHeroAlive(name) then return name end
		-- in its own thread: a refused deployment stops the thread that asks
		startThread(DeployReserveHero, name, x + offsets[i][1], y + offsets[i][2], z)
		sleep(10)
	end
	if IsHeroAlive(name) then return name end
	return nil
end

-- TEST_HERO on the map, or the given hero when there is none or it cannot be deployed
function TestDeployHero(hero)
	if not TEST_HERO or TEST_HERO == "" then return hero end
	local deployed = TestDeploy(TEST_HERO, hero)
	if deployed then return deployed end
	TestLog("cannot deploy "..TEST_HERO..", using "..hero)
	return hero
end

function TestGiveArtifacts(hero, artifacts)
	for i = 1,TestCount(artifacts) do GiveArtefact(hero, artifacts[i]) sleep(1) end
	sleep(2)
	-- owned but not equipped = in the backpack (the slot was taken)
	for i = 1,TestCount(artifacts) do
		local a = artifacts[i]
		TestLog("  artifact "..a..": owned "..(HasArtefact(hero, a) and 1 or 0)..
			", equipped "..(HasArtefact(hero, a, 1) and 1 or 0))
	end
	-- "set ID:worn pieces", as the scripts count them
	local sets = ""
	for set = 1,ARTIFACT_SET_MOON do
		local n = GetArtifactSetItemsCount(hero, set, 1)
		if n > 0 then sets = sets.." "..set..":"..n end
	end
	TestLog("  set pieces:"..sets)
end

-- number of entries of a list
function TestCount(list)
	local n = 0
	while list[n + 1] do n = n + 1 end
	return n
end

-- every artifact off the hero, what a previous step gave or won included
function TestRemoveArtifacts(hero)
	local ids, n = {}, 0
	for id,data in ARTIFACTS_DATA do n = n + 1 ids[n] = id end
	n = n + 1
	ids[n] = ARTIFACT_BLOOD_CRYSTAL
	for i = 1,n do
		for copy = 1,3 do
			if HasArtefact(hero, ids[i]) then RemoveArtefact(hero, ids[i]) sleep(1) end
		end
	end
end

function TestLogArtifacts(hero)
	local owned = ""
	for id,data in ARTIFACTS_DATA do
		if HasArtefact(hero, id) then owned = owned.." "..id end
	end
	TestLog("  artifacts owned:"..owned)
end

function TestLevelUp(hero, levels)
	-- a level up asked while a level up window is open is lost: ask again until the level is reached
	local target = GetHeroLevel(hero) + levels
	while GetHeroLevel(hero) < target do LevelUpHero(hero) sleep(10) end
end

-- the player's Dungeon towns, with the dwellings of the Scouts and the Witches
function TestBuildDungeonDwellings(hero)
	local n = 0
	for i,town in GetObjectNamesByType("TOWN_DUNGEON") do
		if GetObjectOwner(town) == GetObjectOwner(hero) then
			n = n + 1
			if GetTownBuildingLevel(town, TOWN_BUILDING_DWELLING_1) == 0 then
				UpgradeTownBuilding(town, TOWN_BUILDING_DWELLING_1) sleep(2)
			end
			if GetTownBuildingLevel(town, TOWN_BUILDING_DWELLING_2) == 0 then
				UpgradeTownBuilding(town, TOWN_BUILDING_DWELLING_2) sleep(2)
			end
		end
	end
	if n == 0 then TestLog("pick Dungeon for player 1: no Dungeon town") end
end

-- the player's Haven towns
function TestHavenTowns(hero)
	local towns, n = {}, 0
	for i,town in GetObjectNamesByType("TOWN_HEAVEN") do
		if GetObjectOwner(town) == GetObjectOwner(hero) then n = n + 1 towns[n] = town end
	end
	return towns, n
end

function TestSetupHero(hero, sc)
	LogThreadError("TestSetupHero", hero)
	-- add the scenario stacks first so the army is never empty, then drop everything else
	local want = {}
	for i,s in sc.army do
		AddHeroCreatures(hero, s[1], s[2], -1)
		want[s[1]] = (want[s[1]] or 0) + s[2]
	end
	sleep(2)
	-- drop every other stack, checking the result (removals are applied with the next segment)
	for try = 1,5 do
		local extra = 0
		local army = GetHeroArmy(hero)
		for i = 1,7 do
			local c = army[i]
			if c and c ~= 0 then
				local have = GetHeroCreatures(hero, c)
				local keep = want[c] or 0
				TestLog("  army slot "..i..": creature "..c.." x"..have.." (keep "..keep..")")
				if have > keep then
					RemoveHeroCreatures(hero, c, have - keep)
					extra = extra + 1
					sleep(1)
				end
			end
		end
		if extra == 0 then break end
		sleep(3)
	end
	if sc.war_machines then
		for i,wm in sc.war_machines do GiveHeroWarMachine(hero, wm) end
	end
	-- after a restart only the army and the war machines are restored: giving a skill again would hand out its one time
	-- bonuses again
	if TEST_SETUP_DONE then return end
	TEST_SETUP_DONE = not nil
	if sc.haven_dwelling then
		local towns, n = TestHavenTowns(hero)
		if n == 0 then TestLog("pick Haven for player 1: no Haven town") end
		for i,town in towns do
			if GetTownBuildingLevel(town, TOWN_BUILDING_DWELLING_1) == 0 then
				UpgradeTownBuilding(town, TOWN_BUILDING_DWELLING_1)
				sleep(2)
			end
		end
	end
	if sc.levels then
		for i = 1,sc.levels do LevelUpHero(hero) sleep(1) end
	end
	if sc.stats then
		for i,s in sc.stats do ChangeHeroStat(hero, s[1], s[2]) end
	end
	if sc.skills then
		for i,s in sc.skills do
			GiveHeroSkill(hero, s) sleep(1)
			TestLog("  skill "..s..": mastery "..GetHeroSkillMastery(hero, s))
		end
	end
	if sc.spells then
		for i,s in sc.spells do TeachHeroSpell(hero, s) end
	end
	if sc.artifacts then TestGiveArtifacts(hero, sc.artifacts) end
end

function TestStartBattle(hero, sc)
	local n = 0
	for i,e in sc.enemy do n = n + 1 end
	-- StartCombat(hero, enemyHero, stacks, creature1, count1, ...)
	if n == 1 then
		StartCombat(hero, nil, 1, sc.enemy[1][1], sc.enemy[1][2])
	elseif n == 2 then
		StartCombat(hero, nil, 2, sc.enemy[1][1], sc.enemy[1][2], sc.enemy[2][1], sc.enemy[2][2])
	elseif n == 3 then
		StartCombat(hero, nil, 3, sc.enemy[1][1], sc.enemy[1][2], sc.enemy[2][1], sc.enemy[2][2],
			sc.enemy[3][1], sc.enemy[3][2])
	elseif n == 4 then
		StartCombat(hero, nil, 4, sc.enemy[1][1], sc.enemy[1][2], sc.enemy[2][1], sc.enemy[2][2],
			sc.enemy[3][1], sc.enemy[3][2], sc.enemy[4][1], sc.enemy[4][2])
	else
		TestLog("a scenario needs 1 to 4 enemy stacks")
	end
end

function TestRun()
	LogThreadError("TestRun")
	local sc = TestScenarios()[TEST_SCENARIO]
	if not sc then TestLog("unknown scenario "..TEST_SCENARIO) return end
	local hero = TestFindHero()
	if not hero then TestLog("no hero found for a human player") return end
	hero = TestDeployHero(hero)
	TestLog("scenario "..TEST_SCENARIO.." with hero "..hero)
	if sc.battles then
		TestRunBattle(hero, sc.battles[TEST_BATTLES_FOUGHT + 1])
	elseif sc.steps then
		TestRunSteps(hero, sc)
	elseif sc.enemy then
		TestSetupHero(hero, sc)
		TestLogHero("before battle", hero)
		TestStartBattle(hero, sc)
	else
		TestLogHero("before", hero)
		TestSetupHero(hero, sc)
		TestLogHero("skills given", hero)
		TestLevelUp(hero, sc.levels_after or 0)
		local partners = {}
		if sc.partners then partners = TestDeployPartners(hero, sc.partners) end
		if sc.dungeon_dwellings then TestBuildDungeonDwellings(hero) end
		TestWatchDays(hero, partners, sc.level_when_tired)
	end
end

function TestRunBattle(hero, step)
	TestLog("--- battle "..(TEST_BATTLES_FOUGHT + 1)..": "..step.name)
	TestRemoveArtifacts(hero)
	TestSetupHero(hero, { army = step.army })
	TestGiveArtifacts(hero, step.artifacts)
	if step.spells then
		for i,s in step.spells do TeachHeroSpell(hero, s) end
	end
	if step.stats then
		for i,s in step.stats do ChangeHeroStat(hero, s[1], s[2]) end
	end
	if step.mana then ChangeHeroStat(hero, STAT_MANA_POINTS, step.mana) end
	-- 10 per point of Knowledge, so that what the battle adds goes over the maximum
	if step.full_mana then
		sleep(2)
		ChangeHeroStat(hero, STAT_MANA_POINTS,
			10 * GetHeroStat(hero, STAT_KNOWLEDGE) - GetHeroStat(hero, STAT_MANA_POINTS))
	end
	-- the counters of the effects, as the DLL keeps them
	if step.saved then
		for key,value in step.saved do SetGameVar("h5x:"..hero..":"..key, value) end
	end
	sleep(5)
	TestLogHero("before battle", hero)
	TestStartBattle(hero, step)
end

function TestRunSteps(hero, sc)
	TestSetupHero(hero, sc)
	for i = 1,TestCount(sc.steps) do
		local step = sc.steps[i]
		TestLog("--- "..step.name)
		TestRemoveArtifacts(hero)
		sleep(10)
		-- the base to compare with
		TestLogHero("without artifacts", hero)
		TestGiveArtifacts(hero, step.artifacts)
		TestLogHero("before", hero)
		if step.levels then TestLevelUp(hero, step.levels) end
		sleep(TEST_STEP_PAUSE)
		TestLogHero("after", hero)
	end
	TestLog("all steps done")
end

function TestDeployPartners(hero, loadouts)
	local partners = {}
	for i = 1,TestCount(loadouts) do
		local partner = TEST_PARTNERS[i] and TestDeploy(TEST_PARTNERS[i], hero)
		if partner then
			sleep(10)
			TestGiveArtifacts(partner, loadouts[i])
			partners[i] = partner
		else
			TestLog("cannot deploy the partner "..i)
		end
	end
	return partners
end

function TestLogHero(when, hero)
	TestLog(when..": "..hero..", day "..GetDate(DAY)..", level "..GetHeroLevel(hero)..
		", attack "..GetHeroStat(hero, STAT_ATTACK)..", defense "..GetHeroStat(hero, STAT_DEFENCE)..
		", spellpower "..GetHeroStat(hero, STAT_SPELL_POWER)..", knowledge "..GetHeroStat(hero, STAT_KNOWLEDGE)..
		", experience "..GetHeroStat(hero, STAT_EXPERIENCE)..", mana "..GetHeroStat(hero, STAT_MANA_POINTS)..
		", movement "..GetHeroStat(hero, STAT_MOVE_POINTS)..
		", luck "..GetHeroStat(hero, STAT_LUCK)..", morale "..GetHeroStat(hero, STAT_MORALE))
	local player = GetObjectOwner(hero)
	TestLog("  wood "..GetPlayerResource(player, WOOD)..", ore "..GetPlayerResource(player, ORE)..
		", mercury "..GetPlayerResource(player, MERCURY)..", crystal "..GetPlayerResource(player, CRYSTAL)..
		", sulfur "..GetPlayerResource(player, SULFUR)..", gem "..GetPlayerResource(player, GEM)..
		", gold "..GetPlayerResource(player, GOLD))
	local spells, army = "", ""
	for tier,list in SPELLS_BY_TIER do
		for i,spell in list do
			if KnowHeroSpell(hero, spell) then spells = spells.." "..spell end
		end
	end
	local slots = GetHeroArmy(hero)
	for i = 1,7 do
		if slots[i] and slots[i] ~= 0 then army = army.." "..slots[i].." x"..GetHeroCreatures(hero, slots[i])..";" end
	end
	TestLog("  spells:"..spells)
	TestLog("  army:"..army)
	local sc = TestScenarios()[TEST_SCENARIO]
	if sc and sc.haven_dwelling then
		for i,town in TestHavenTowns(hero) do
			TestLog("  Peasants to recruit in "..town..": "..GetObjectDwellingCreatures(town, CREATURE_PEASANT))
		end
	end
	if sc and sc.dungeon_dwellings then
		for i,town in GetObjectNamesByType("TOWN_DUNGEON") do
			if GetObjectOwner(town) == player then
				TestLog("  to recruit in "..town..": "..GetObjectDwellingCreatures(town, CREATURE_SCOUT).." Scouts, "..
					GetObjectDwellingCreatures(town, CREATURE_WITCH).." Witches")
			end
		end
	end
end

function TestWatchDays(hero, partners, level_when_tired)
	local day, tired_day = 0, 0
	while IsHeroAlive(hero) do
		if GetDate(DAY) ~= day then
			-- the game and the scripts apply the new day first
			sleep(10)
			day = GetDate(DAY)
			TestLogHero("values", hero)
			for i,partner in partners do
				TestLogHero("values", partner)
				TestLogArtifacts(partner)
			end
			if day < TEST_AI_RELEASE_DAY then
				TestSetAI(nil)
			elseif day == TEST_AI_RELEASE_DAY then
				TestSetAI(not nil)
				TestLog("computer players released")
			end
		end
		-- out of movement a second time (the Boots gave some back the first time): a level up
		if level_when_tired and tired_day ~= day and GetHeroStat(hero, STAT_MOVE_POINTS) < 100 then
			sleep(10)
			if GetHeroStat(hero, STAT_MOVE_POINTS) < 100 then
				tired_day = day
				TestLogHero("out of movement", hero)
				TestLevelUp(hero, 1)
				sleep(10)
				TestLogHero("after the level up", hero)
			end
		end
		sleep(5)
	end
end

function TestMain()
	LogThreadError("TestMain")
	-- wait for the mod's startup (scripts, hero initialization, starting armies)
	while not (Init and HEROES and InitializeArmy) do sleep(5) end
	TestSetAI(nil)
	sleep(40)
	TestHookResults()
	TestRun()
end

function TestAfterCombat()
	LogThreadError("TestAfterCombat")
	sleep(TEST_RESTART_DELAY)
	local hero = TestFindHero()
	if hero then TestLogHero("after combat", TestDeployHero(hero)) end
	TEST_BATTLES_FOUGHT = TEST_BATTLES_FOUGHT + 1
	local sc = TestScenarios()[TEST_SCENARIO]
	local battles = TEST_BATTLES
	if sc.battles then
		battles = TestCount(sc.battles)
		if hero then
			hero = TestDeployHero(hero)
			TestLogArtifacts(hero)
			-- the counters the DLL keeps: preset before the battle, one more after a victory
			local step = sc.battles[TEST_BATTLES_FOUGHT]
			if step.saved then
				for key,value in step.saved do
					TestLog("  counter "..key..": "..value.." before, "..GetGameVar("h5x:"..hero..":"..key).." after")
				end
			end
		end
	end
	if TEST_BATTLES_FOUGHT < battles then TestRun() end
end

-- run after the mod's own combat results handler (registered by name, so redefining it is enough)
function TestHookResults()
	if CombatResultsHandler and not TEST_OLD_RESULTS_HANDLER then
		TEST_OLD_RESULTS_HANDLER = CombatResultsHandler
		function CombatResultsHandler(combatIndex)
			TEST_OLD_RESULTS_HANDLER(combatIndex)
			startThread(TestAfterCombat)
		end
	end
end

startThread(TestMain)
