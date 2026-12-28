# Adventure map hero specializations: inventory

Sources (read-only research):
- Lua: `G:\__H5__\heroes-expansion\game_data\lua\scripts\advmap\routines\heroes-routines-advmap.lua` (R), `advmap\handlers\heroes-manager.lua`, `advmap-manager.lua`, plus hero branches in `skills-routines-advmap.lua`, `skills-manager.lua`, `artifacts-routines-advmap.lua`, `towns-manager.lua`, `custom-abilities.lua`.
- Texts: `G:\__H5__\heroes-expansion\game_texts\texts-EN\Text\Game\Heroes\Specializations\<dir>\Description.txt` (`<dir>` given per hero). Text is condensed below.
- Hero data: `game_data\heroes\MapObjects\<faction>\*.xdb` (spec ID, starting skills, spells).
- DLL effect files: `G:\__H5__\H5X_DLL\src\heroes\<faction>\`. Every existing one is combat/stat only, so none covers an adventure part. The only DLL adventure coverage of a hero is `src\patches\HeroSpecEnlightened.cpp` (Ranleth).
- "ENGINE" = built into H5X.exe on the spec ID (found by scanning `has_hero_spec` calls; values in `game_data\core\GameMechanics\RPGStats\DefaultStats.xdb`). Not tested in game.

Tags. M (moment): START (game start / first recruitment), DAY, WEEK, LEVEL, SKILL, COMBAT (after), VISIT (town), POLL (continuous), BUTTON, PASSIVE (live stat/rule query).
O (operation): ADD_ARMY, REMOVE_ARMY, UPGRADE_ARMY, ARMY_GARRISON (map object/town garrison), DWELLING (recruit stock), BUILD (town building), STAT (primary stat/luck/morale), MOVE, MANA, EXP, LEVELUP, RES, ART, SPELL, SKILL_GIVE, WARMACHINE, FOG, CARAVAN, DIPLO, TRAIN, READ_BATTLE (dead stacks / army value), COUNTER (saved state), OTHER_HEROES, UI (prompt / flying sign).
Ownership: E = engine already does it, L = Lua, D = DLL.

## HAVEN

### Duncan - HERO_SPEC_COURTIER - `Haven/Duncan`
- Text: neutrals join more easily (+10%/level army evaluation); Leadership caravan transfer +1%/level; gold and resources after battles; Courage absolute mastery after 3 perks.
- M: PASSIVE COMBAT SKILL. O: DIPLO CARAVAN RES SKILL_GIVE
- Who: diplomacy E (`Courtier_DiplomacyBonusPerLevel` 0.1, 0x008E1D87); spoils of war E (0x00AF4010); caravan L (skills `Routine_` leadership, bonus+level); absolute L (skills-manager `CheckForAbsolute`).
- Diff: spoils are computed from hire cost of the defeated army, mostly one resource type/gold: text says "Gold and resources" (probably fine). DLL: none.

### Maeve - no spec ID - `Haven/Maeve`
- Text: (combat part) ; Peasants give 1 gold each on level up; 4.2 x level (rounded) bonus Peasants per week in Haven towns and Peasant Huts.
- M: WEEK LEVEL. O: DWELLING RES
- Diff: Lua truncates instead of rounding; only towns with dwelling 1; huts must be owned. Tax counts all 3 peasant types. Engine has a vanilla PEASANTS spec (daily gold) but Maeve has no ID. DLL: Maeve.cpp (combat).

### Dougal (Orrin) - HERO_SPEC_ARCHERS - `Haven/Dougal`
- Text: train Peasants (in army, unupgraded) into Archers for free when visiting a Haven town, up to the Training Grounds weekly capacity.
- M: VISIT WEEK START. O: REMOVE_ARMY ADD_ARMY TRAIN UI COUNTER
- Diff: Lua is BROKEN: uses undefined `amount` in Remove/AddHeroCreatures; capacity hardcoded 7, +13 if Monument to Fallen Heroes (text says Training Grounds capacity; DefaultStats 7 / 20 upgraded). Needs dwellings 1 and 2. Related: D `TrainingGrounds.cpp` removes the class requirement for the training window (native option: free cost in that window). DLL hero file: Dougal.cpp (combat).

### Klaus (Sarge) - HERO_SPEC_JOUSTING - `Haven/Klaus`
- Text: builds Stables in the recruitment town (if already built, +1 Cavalier); reveals all map Stables.
- M: START. O: BUILD ADD_ARMY FOG
- Diff: Lua loops over towns with `IsHeroInTown(radius 1)`; adds to existing tier-6 stack type. Reveal radius 5. DLL: Klaus.cpp (combat).

### Isabell - HERO_SPEC_CHOSEN_BY_GODS - `Haven/Isabell`
- Text: permanent +2 Luck; Courage absolute mastery. (Strength effect = combat.)
- M: START SKILL. O: STAT SKILL_GIVE
- Diff: luck given once by script. DLL: none.

### Nicolai - HERO_SPEC_SUZERAIN - `Haven/Nicolai`
- Text: +250 gold/day; Haven training cost -1%/level; weekly experience = 0.1 x Level x Gold (rounded down); +1 all primary stats every 10 levels.
- M: DAY PASSIVE WEEK LEVEL. O: RES TRAIN EXP STAT
- Who: gold E (0x00B4E116, 250); training discount E (0x00CD3A46, `Suserain_CostDiscount` = level %); exp L; stats L.
- Diff: Lua ratio is (0.1 + 0.01 x level) x gold, not 0.1 x level x gold. At level 10 Lua gives 0.2 x gold, the text reads as 1.0 x gold. AMBIGUOUS, ask. DLL: none.

### Gabrielle (RedHeavenHero06) - HERO_SPEC_GRIFFINS - `Haven/Gabrielle`
- Text: bonus movement points from Griffins in army: 20 per Griffin, decreasing the more there are.
- M: DAY POLL. O: MOVE
- Diff: workaround thread: cannot raise max, so refunds 20 x (1 - i/n) points only once the hero has spent some, during the player's turn (lost if turn ends early; total about 10 x n, unbounded). Native: add to daily movement (func_GetHeroMovementPoints). The decreasing curve is unspecified. DLL: Gabrielle.cpp (combat).

### Alaric - HERO_SPEC_MIND_CLEANER - `Haven/Alaric`
- Text: build/upgrade Monastery in recruitment town, if already upgraded add Priests = 2 x weeks passed; after every victory convert 1% of Peasants into Priests (min 1).
- M: START COMBAT. O: BUILD DWELLING REMOVE_ARMY ADD_ARMY
- Diff: conversion is 1 + trunc(1%) (101 peasants give 2); only the first peasant type found. First build zeroes the priest stock. DLL: none (counterspell is engine).

## PRESERVE

### Linaas (Wyngaal) - HERO_SPEC_RASH - `Preserve/Wyngaal`
- Text: +1% movement per 3 levels; -2%/level foreign terrain penalty; Logistics weekly production bonus +5%/level.
- M: PASSIVE WEEK. O: MOVE DWELLING
- Who: movement and penalty E (0x00B4DE80, 0x00B50079); Logistics L (skills `Routine_LogisticsWeeklyProd`, last visited town).
- Diff: engine applies level x `Rash_MovePointsIncreasePerPevel` 0.01 = 1% per LEVEL (text: per 3 levels). Verify. DLL: Linaas.cpp (combat).

### Kyrre - HERO_SPEC_TALENTED_WARRIOR - `Preserve/Kyrre`
- Text: +2%/level battle experience; weekly experience "1000 + 50 x (Level+10) per victory". (Innate Talented Warrior = skill.)
- M: PASSIVE WEEK. O: EXP COUNTER
- Who: battle exp E (0x00AF34EE, 0.02); weekly L.
- Diff: Lua = 1000 + victories x 50 x (L+10); text can also read (1000 + 50(L+10)) x victories. DLL: none.

### Nadaur - HERO_SPEC_ELVEN_FURY - `Preserve/Talanar`
- Adventure part: Avenger absolute mastery only. M: SKILL. O: SKILL_GIVE. L. DLL: Nadaur.cpp (combat).

### Heam (Findan) - HERO_SPEC_ELVES - `Preserve/Findan`
- Text: Hunters weekly production in Sylvan towns +10% every 3 levels; build/upgrade Avenger's Guild in recruitment town, else +1 Attack and Knowledge.
- M: START WEEK. O: BUILD STAT DWELLING
- Diff: Lua adds trunc(0.5 x level x (1 + 0.5 grail + 0.5 (fort-1))) Wood Elves per owned town with dwelling 3 (about equal to 14 growth x 10%/3 levels but continuous, not per 3 levels). Native: growth percentage. DLL: Heam.cpp (combat).

### Arniel - no spec ID - `Preserve/Arniel`
- Text: +1 Wolf every day, plus level Wolves at each week start.
- M: DAY. O: ADD_ARMY
- Diff: none. DLL: Arniel.cpp (combat, includes Houndmasters).

### Diraya - HERO_SPEC_CALL_OF_THE_WASP - `Preserve/Dirael`
- Text: all Pixies in army upgraded to Sprites for free.
- M: POLL. O: UPGRADE_ARMY
- Diff: polling workaround; remove + add can move the stack to another slot. Native: hook army change. DLL: Diraya.cpp (combat).

### Vinrael - HERO_SPEC_HASTE - `Preserve/Vinrael`
- Text: every 4 levels, gain Air Elementals equal to Knowledge.
- M: LEVEL. O: ADD_ARMY
- Diff: none (no handling of a full army anywhere). DLL: Vinrael.cpp (combat).

### Vaniel (Tieru) - no spec ID - `Preserve/Tieru`
- Text: build/upgrade Magic Guild in recruitment town; gain 2^(guild level before) - 1 Druids.
- M: START. O: BUILD ADD_ARMY
- Diff: none notable. DLL: Vaniel.cpp (combat).

### Itil (Ylthin) - HERO_SPEC_UNICORNS - `Preserve/Ylthin`
- Text: each week, Unicorns available in Sylvan towns join the army, at most 0.75 x level (rounded); Unicorn Horn Bow after 25 victories.
- M: WEEK COMBAT. O: DWELLING ADD_ARMY ART COUNTER UI
- Diff: truncates; the cap applies per town (several towns multiply it). DLL: none.

### Elleshar - HERO_SPEC_FEATHER_MAGE - `Preserve/Elleshar`
- Text: every 6 victories +1 mastery in a known magic school; 1000 exp if none known; +1 primary stat for a school already expert (Light Def, Dark Att, Destr SP, Natural Know). (+1 initiative engine.)
- M: COMBAT. O: SKILL_GIVE EXP STAT COUNTER
- Diff: Lua upgrades a random school AND gives the stat for every expert school in the same trigger; 1000 exp also when all known are expert. AMBIGUOUS. DLL: none.

### Melodia - HERO_SPEC_FOREST_GUARDIAN - `Preserve/Melodia`
- Adventure part: Avenger absolute. M: SKILL. O: SKILL_GIVE. L. DLL: none.

## FORTRESS

### Ingvar - HERO_SPEC_DEFENDER - `Fortress/Ingvar`
- Text: daily new Defenders = half hero level; Runelore absolute.
- M: DAY SKILL. O: ADD_ARMY SKILL_GIVE
- Diff: Lua gives trunc(0.3 x level), not half. MISMATCH. DLL: none.

### Rolf - HERO_SPEC_BEAR_RIDERS - `Fortress/Rolf`
- Text: after a won battle revive dead Bear Riders up to 1 + trunc(0.66 x L); movement bonus 10 per Bear Rider, decreasing the more there are.
- M: COMBAT DAY POLL. O: ADD_ARMY READ_BATTLE MOVE
- Diff: movement thread is flat 10 (no decrease) with same refund workaround as Gabrielle. DLL: none.

### Hangvul (Hangvul2) - no spec ID - `Fortress/Hangvul`
- Text: Thanes auto-upgraded to Thunder Thanes; each week 10 + 2L Dwarven Workers in each owned resource building; workers +1% daily production each (rounded down, max 400); in town: +2 gold/day each, +1 weekly Thane per 100.
- M: POLL WEEK DAY. O: UPGRADE_ARMY ARMY_GARRISON RES DWELLING
- Diff: base production table hardcoded (RESOURCE_GENERATING_OBJECTS, abandoned mine 500, Dwarven Warren random resource); Thanes need dwelling 6; uses custom CREATURE_DWARF_WORKER. DLL: Hangvul.cpp (combat).

### Wulfstan - HERO_SPEC_WAR_MACHINES - `Fortress/Wulfstan`
- Text: wears Ring of Machine Affinity; builds Blacksmith in recruitment town, if already built gets all war machines.
- M: START. O: ART BUILD WARMACHINE
- Diff: Lua gives only tent + ammo cart (ballista comes from hero data). DLL: Wulfstan.cpp (combat).

### KingTolghar - HERO_SPEC_MOUNTAIN_KING - `Fortress/KingTolghar`
- Text: permanent +1 Morale and Luck.
- M: START. O: STAT. Diff: none. DLL: none.

### Egil (Erling) - HERO_SPEC_MAGISTER - `Fortress/Erling`
- Text: build/upgrade Runic Shrine in recruitment town, gain Spellpower = its level.
- M: START. O: BUILD STAT. Diff: none notable. DLL: Erling.cpp (combat).

### Vilma (Hedwig) - HERO_SPEC_EVASIVE - `Fortress/Hedwig`
- Text: doubles the Defense attribute from the Defense skill.
- M: LEVEL SKILL. O: STAT. L (skills `Routine_CheckDefense`). DLL: Hedwig.cpp (combat).

### Brand - HERO_SPEC_WEILDER_OF_FIRE - `Fortress/Brand`
- Text: Blazing Spellbook after 10 victories.
- M: COMBAT. O: ART COUNTER UI. Diff: none. DLL: Brand.cpp (combat).

### Ebba (Bersy) - HERO_SPEC_ECONOMIST - `Fortress/Bersy`
- Text: learns a new Runic spell each week; per known Runic spell +1 all primary stats and a random spell of the same tier; Rune of Flame every 8 levels; Runelore absolute. (Fine Rune chance engine.)
- M: WEEK POLL LEVEL SKILL. O: SPELL STAT ART SKILL_GIVE COUNTER
- Diff: polling detects runes learnt from any source. Native: hook spell learning. DLL: none.

No adventure part: Skeggy (AXE_MASTER, starting skills are data), Tazar (FURIOUS, commander/warcries are data), Una (DISRUPTER, Earth Shatter spell is data).

## ACADEMY

### Havez - HERO_SPEC_GREMLINS - `Academy/Havez`
- Text: each day every other hero who has Gremlins receives level new Gremlins.
- M: DAY. O: ADD_ARMY OTHER_HEROES
- Diff: Lua restricts to Academy heroes. DLL: Havez.cpp (combat).

### Maahir - HERO_SPEC_TALENTED_WARRIOR - `Academy/Maahir`
- Text: +2%/level battle exp; other heroes gain daily 1% of his total exp; weekly +1 Knowledge per 10 levels.
- M: PASSIVE DAY WEEK. O: EXP OTHER_HEROES STAT
- Who: battle exp E; rest L.
- Diff: Lua gives 1 + trunc(L/10), one more than the text. MISMATCH. DLL: none.

### Razzak - HERO_SPEC_GOLEMS - `Academy/Razzak`
- Text: weekly assemble 2 Gargoyles into 1 Golem (max golems = level); after battles repair destroyed Golems for 1 Gargoyle each; +1 Ore per Golem crafted.
- M: WEEK COMBAT. O: REMOVE_ARMY ADD_ARMY RES READ_BATTLE UI
- Diff: weekly path gives Ore = gargoyles consumed (2 per golem). MISMATCH. Repair only for the winner. Tier mapping stone/obsidian/marble gargoyle to iron/steel/obsidian golem. DLL: none.

### Galib (Tan) - HERO_SPEC_RADIANT - `Academy/Galib`
- Text: after every victory +1 free Djinn; dead Djinns respawn for 10 mana each, total cost -1 per remaining Djinn; Djinns produce level gold each per day.
- M: COMBAT DAY. O: ADD_ARMY MANA RES READ_BATTLE
- Diff: bug: with no dead Djinn the cost is negative, so mana is added. Cap formula 0.1 x (mana + djinns). DLL: none.

### Nathir (Astral) - HERO_SPEC_BOMBARDIER - `Academy/Nathir`
- Text: +1 Sulfur after every battle; each day exp = 5 x Sulfur x Level.
- M: COMBAT DAY. O: RES EXP
- Diff: only after victories (dispatch is winner-only; text "every battle"). DLL: Nathir.cpp (combat).

### Theodorus (Timerkhan) - no spec ID - `Academy/Theodorus`
- Text: in an Academy town gains Knowledge = level until leaving; on level up random resources 0..1+L/2 (not gold); Artificier absolute.
- M: VISIT POLL LEVEL SKILL. O: STAT RES SKILL_GIVE
- Diff: removal polls hero position (workaround; breaks if garrisoned, moved by others, or saved mid-state). DLL: none.

### Davius - no spec ID - `Academy/Davius`
- Text: every 10 levels build/upgrade Silver Pavilion in an Academy town regardless of prerequisites; if nothing to build add Level x number of Academy towns Rakshasas. (Training access is data.)
- M: LEVEL. O: BUILD ADD_ARMY
- Diff: none notable. DLL: Davius.cpp (combat).

### Cyrus - HERO_SPEC_MAGES - `Academy/Cyrus`
- Text: from level 20, doubles weekly Mage production in your Academy towns.
- M: WEEK. O: DWELLING
- Diff: Lua adds round(10 x fort/grail multiplier) instead of doubling the real growth. DLL: Cyrus.cpp (combat).

### Minasli - no spec ID - `Academy/Minasli`
- Text: weekly round(0.3L) Arcane Eagles; +1 per level up; eagles that died in battle return as Phoenixes after 28 days - 1 per 2 levels.
- M: WEEK LEVEL COMBAT DAY. O: ADD_ARMY READ_BATTLE COUNTER
- Diff: none notable; delayed queue must be saved; winner only. DLL: none.

### Rissa - HERO_SPEC_FEATHER_MAGE - `Academy/Rissa`
- Text: adventure ability transferring remaining movement points to other heroes, mana cost (5% - 0.1%/level) of the points.
- M: BUTTON DAY START. O: MOVE MANA OTHER_HEROES UI
- Diff: every other hero receives the FULL amount (duplication); once per day; cost = 0.001 x points x (51 - L). AMBIGUOUS whether split or copied. Uses CUSTOM_ABILITY_3 button. DLL: Rissa.cpp (combat).

### Zehir - HERO_SPEC_MASTER_OF_ELEMENTS - `Academy/Zehir`
- Text: doubles weekly elemental reinforcements from the Warriors of Sky/Mountain/Magma/Sea skills.
- M: WEEK. O: ADD_ARMY. L (skills `Routine_WeeklyElementalWarriors`). DLL: Zehir.cpp (combat).

No adventure part: Nur (INEXHAUSTIBLE, combat/engine).

## DUNGEON

### Ohtarig (Vayshan) - HERO_SPEC_SAVAGE - `Dungeon/Vayshan`
- Text: daily gold per Scout = 1 per 5 levels.
- M: DAY. O: RES. Diff: none. DLL: Vayshan.cpp (combat).

### Urunir (Yrwanna) - HERO_SPEC_WITCHES - `Dungeon/Yrwanna`
- Text: gains Blood Crystals by killing enemies, requirement +10% each time; each crystal held: +1 weekly Blood Witch production, +250 exp/day, +250 movement and +10 mana (overflow) on level up.
- M: COMBAT DAY WEEK LEVEL. O: ART READ_BATTLE DWELLING EXP MOVE MANA COUNTER
- Who: drop L (R); crystal effects L (artifacts routines, by item count, so any holder benefits; crystals also from Bloodstone building).
- Diff: "amount of enemies to kill" is implemented as weighted value dead x 2^tier, first 1000. AMBIGUOUS. Overflow mana uses a temporary Knowledge trick. DLL: none.

### Ferigl (Sorgal) - HERO_SPEC_RIDERS - `Dungeon/Sorgal`
- Text: daily round(0.12L) Riders.
- M: DAY. O: ADD_ARMY. Diff: none. DLL: Sorgal.cpp (combat).

### Raelag - no spec ID - `Dungeon/Raelag`
- Text: after victory chance to find a missing Dragon set piece (army value, +2%/level); build/upgrade Dragon Spire in a Dungeon town once the full set is gathered; Arcanism absolute. (Permanent dragon = combat.)
- M: COMBAT POLL SKILL. O: ART BUILD READ_BATTLE SKILL_GIVE COUNTER
- Diff: chance = 2L + value/1000 + missing - 8 (percent); set = artifact IDs 36..43; "gathered" = 8 equipped pieces. DLL: Raelag.cpp (combat).

### Inagost (Sinitar) - HERO_SPEC_POWER_BARGAIN - `Dungeon/Sinitar`
- Adventure part: Arcanism absolute. M: SKILL. O: SKILL_GIVE. L. DLL: none.

### Ranleth - HERO_SPEC_DARK_ACOLYTE - `Dungeon/Ranleth`
- Text: Learning experience and Knowledge bonuses doubled; Intelligence 6 Knowledge instead of 4; Exaltation 6 Spellpower instead of 4; Meditation restores mana beyond limit, growing with level. (Innate Enlightened +2 Know / 1500 exp = skill.)
- M: PASSIVE LEVEL SKILL BUTTON. O: EXP STAT MANA
- Who: exp D (`HeroSpecEnlightened.cpp`); Knowledge and Intelligence L (skills routines); Meditation E (Dark Ritual spell, +2 x level mana, 0x00864800).
- Diff: Exaltation 6 appears NOT implemented anywhere (D `Exaltation.cpp` sets 4 for everyone). DLL hero file: none.

### Eruina - HERO_SPEC_MATRON_SALVO - `Dungeon/Eruina`
- Text: builds the Chamber of Arcanes in recruitment town, else +3 Knowledge; +1 permanent Luck.
- M: START. O: BUILD STAT. Diff: none notable (building constant HALL_OF_INTRIGUE). DLL: Eruina.cpp (combat).

### Kelodin (Shadya) - no spec ID - `Dungeon/Shadya`
- Text: an extra level up every 5 levels; weekly, in Dungeon towns, Scouts become Blood Witches (up to 1.25L) and Riders become Shadow Witches (up to 0.25L).
- M: LEVEL WEEK. O: LEVELUP DWELLING
- Diff: Lua triggers at level mod 6 (workaround: the free level counts). AMBIGUOUS. Needs both dwellings; limit is per town. DLL: Shadya.cpp (combat).

### Dalom (Lethos) - HERO_SPEC_POISONER - `Dungeon/Lethos`
- Text: weekly round(0.4L) Manticores. M: WEEK. O: ADD_ARMY. Diff: none. DLL: none.

### Sephinroth - no spec ID - `Dungeon/Sephinroth`
- Text: innate Forbidden Power: +1 Spellpower each week. (Spells are hero data.)
- M: WEEK. O: STAT. Diff: implemented in the hero routine, not as a skill effect. DLL: none.

No adventure part: Darkstorm (MINOTAURS, combat, commander data), Sylsai (no ID, Berserk is data).

## NECROPOLIS

### Vladimir (Pelt) - HERO_SPEC_BLOODDRINKER - `Necropolis/Vladimir`
- Text: each level up grants 50 x level movement points. M: LEVEL. O: MOVE. Diff: one-time points (can exceed max), matches "refreshes". DLL: Vladimir.cpp (combat).

### Arantir - HERO_SPEC_COURTIER - `Necropolis/Arantir`
- Text: diplomacy +10%/level; Leadership caravans +50% of defeated undead; gold and resources after battles.
- M: PASSIVE COMBAT. O: DIPLO CARAVAN RES
- Who: diplomacy and spoils E; caravan L (skills, +50 when creature is its own undead form). DLL: none.

### Orson (Straker) - HERO_SPEC_ZOMBIES - `Necropolis/Orson`
- Text: revive lost Zombies after battles (max = level); build/upgrade Crypt in recruitment town, else +3 Spellpower.
- M: START COMBAT. O: ADD_ARMY READ_BATTLE BUILD STAT. Diff: winner only. DLL: Orson.cpp (combat).

### Lucretia (Tamika) - HERO_SPEC_VAMPIRES - `Necropolis/Lucretia`
- Text: cannot learn Dark Magic by leveling; granted after 13 victories.
- M: COMBAT. O: SKILL_GIVE COUNTER UI
- Diff: the block on level-up is not in Lua (hero class data, to confirm). DLL: none.

### Xerxon - HERO_SPEC_BLACK_KNIGHTS - `Necropolis/Xerxon`
- Text: +1 Black Knight each week; resurrect dead Black Knights up to ceil(1% x level x original stack); Necromancy absolute.
- M: WEEK COMBAT SKILL. O: ADD_ARMY READ_BATTLE SKILL_GIVE. Diff: none. DLL: none.

### Effig (Raven) - HERO_SPEC_REANIMATOR - `Necropolis/Raven`
- Text: weekly extra Skeletons 2.5L, Zombies 1.3L, Ghosts 0.5L in your Necropolis towns; Necromancy absolute.
- M: WEEK SKILL. O: DWELLING SKILL_GIVE. Diff: per town with the dwelling. DLL: none.

### Archilus - HERO_SPEC_AVATAR_OF_DEATH - `Necropolis/Archilus`
- Text: builds Dragon Tombstone in recruitment town (building may spawn Bone Dragons daily).
- M: START. O: BUILD. Spawn itself is a town routine (`Routine_DragonTombstone`). DLL: Archilus.cpp (combat).

### Thant - HERO_SPEC_MALEDICTOR - `Necropolis/Thant`
- Text: daily round(0.3L) Mummies. M: DAY. O: ADD_ARMY. Diff: none. DLL: Thant.cpp (combat).

### Sandro - no spec ID - `Necropolis/Sandro`
- Text: starts with Sandro's Cloak and Mind Control; new Liches on level up = 1 per 5 Knowledge.
- M: START LEVEL. O: ART ADD_ARMY. Diff: spell comes from data. DLL: Sandro.cpp (combat).

### Ornella (OrnellaNecro) - no spec ID - `Necropolis/Ornella`
- Text: daily chance of a Frozen Kingdom set artifact: 5% Icicle and Heart, 1% Crown and Spear, probability increased 5% per level; never the same twice.
- M: DAY. O: ART COUNTER
- Diff: p x (1 + 0.05L); max one artifact per day, order of rolls undefined. DLL: Ornella.cpp (combat).

### Deirdre (Nemor) - HERO_SPEC_DARK_EMISSARY - `Necropolis/Deirdre`
- Text: at level 15 stronger Banshee Howl; at level 25 extra effect.
- M: LEVEL. O: ART
- Diff: WORKAROUND: gives hidden artifacts 251+252 (lvl 15) and 253+254 (lvl 25) to trigger vanilla artifact-set effects (MAGIS, NECROMANCERS). Native should key the Howl effects on hero level and give nothing (combat work). `HeroLostBattle` strips artifacts 200..254 from the loser for the winner. DLL: Deirdre.cpp (start-of-combat howl only).

No adventure part: Kaspar (EMPIRIC, tent is combat: E/D `HeroSpecEmbalmer.cpp`).

## INFERNO

### Grok - HERO_SPEC_BEATER - `Inferno/Grok`
- Text: movement +5% + 1% per 2 levels. M: PASSIVE. O: MOVE. E (0x00B4DDFF, `Beater_*`). DLL: Grok.cpp (combat).

### Guarg (Grawl) - HERO_SPEC_HOUNDS - `Inferno/Grawl`
- Text: weekly round(0.9L) Hell Hounds. M: WEEK. O: ADD_ARMY. Diff: none. DLL: Guarg.cpp (combat).

### Ash - HERO_SPEC_OFFENDER - `Inferno/Ash`
- Text: +1 Attack every 5 levels. M: LEVEL. O: STAT. Diff: none. DLL: Ash.cpp (combat).

### Nymus - HERO_SPEC_GATE_KEEPER - `Inferno/Nymus`
- Text: builds Infernal Loom in recruitment town, else 5000 exp; Gating absolute. (Gating +1%/level engine, combat.)
- M: START SKILL. O: BUILD EXP SKILL_GIVE. Diff: none. DLL: none.

### Agrael - HERO_SPEC_WEILDER_OF_FIRE - `Inferno/Agrael`
- Text: after 25 victories learns Armageddon and teaches all other heroes.
- M: COMBAT. O: SPELL OTHER_HEROES COUNTER UI
- Diff: heroes hired later do not get it. DLL: Agrael.cpp (combat).

### Orlando - no spec ID - `Inferno/Orlando`
- Text: victories give a large bonus of exp and gold by defeated army value; at day start in an Inferno town gate may buy a creature building (250 gold per wood/ore, 500 per rare, -1%/level); Gating absolute.
- M: COMBAT DAY SKILL. O: EXP RES BUILD MOVE READ_BATTLE UI SKILL_GIVE
- Diff: value = sum count x (2 tier + 2^tier), exp x1.5, gold x1. Building prices hardcoded, no prerequisite check, costs 500 movement (not in text), AI excluded. DLL: none.

### Biara - HERO_SPEC_SUCCUBUSES - `Inferno/Biara`
- Text: on each level up, 1 + L/3 Succubi. M: LEVEL. O: ADD_ARMY. Diff: 1 + trunc(0.34L). DLL: none (D `HeroSpecTemptress.cpp` is combat).

### Deleb - no spec ID - `Inferno/Deleb`
- Text: +1 Sulfur per level up. M: LEVEL. O: RES. Diff: none. DLL: Deleb.cpp (combat).

### Sovereign (Khabeleth) - HERO_SPEC_DEMON_HUNTER - `Inferno/Sovereign`
- Text: weekly every Inferno stack grows by 1% x level of that creature's total weekly production in the kingdom.
- M: WEEK. O: ADD_ARMY
- Diff: Lua re-computes production by hand (town tiers x fort/grail, external dwellings, military posts) and only for the first stack of each tier. Native: ask the engine for real growth. DLL: Sovereign.cpp (combat).

No adventure part: Sheltem, Malustar, Marder.

## STRONGHOLD

### Kragh (Hero1) - HERO_SPEC_WAYLAYER - `Stronghold/Kragh`
- Text: after every victory gain orc creatures that took part: trunc(1.5L / (T(T+1))).
- M: COMBAT. O: ADD_ARMY READ_BATTLE. Diff: tier 6 (Wyvern) excluded, as the text lists; one stack per tier. DLL: Kragh.cpp (combat).

### Kilghan (Hero9) - HERO_SPEC_GOBLIN_KING - `Stronghold/Kilghan`
- Text: each week 10 x level Goblins (or upgrades) join.
- M: WEEK. O: ADD_ARMY
- Who: E (0x00B508CC, `GoblinKing_GoblinsWeeklyIncome`); no Lua.
- Diff: engine formula is 10 x (level-1) as read from the code; verify timing and value. DLL: Kilghan.cpp (combat).

### Telsek (Hero8) - HERO_SPEC_GRIM_FIGHTER - `Stronghold/Telsek`
- Adventure part: Blood Rage absolute. M: SKILL. O: SKILL_GIVE. L. DLL: Telsek.cpp (combat).

### Garuna (Hero3) - HERO_SPEC_CENTAUR_MISTRESS - `Stronghold/Garuna`
- Text: Centaur weekly production +20% in Stronghold towns; starts with Centaur Crossbow.
- M: START WEEK. O: ART DWELLING. Diff: round(2 x multiplier) hardcodes 20% of growth 10. DLL: none.

### Gorshak (Hero4) - HERO_SPEC_ORC_ELDER - `Stronghold/Gorshak`
- Text: +1 Attack and Defense every 10 battles won; build/upgrade Chamber of Wrath in recruitment town.
- M: START COMBAT. O: BUILD STAT COUNTER UI. Diff: first build sets the recruit stock to 0. DLL: none.

### ShakKarukat (Hero6) - HERO_SPEC_WYVERN_TAMER - `Stronghold/ShakKarukat`
- Text: builds Fort in recruitment town, else +1 Wyvern; new Wyvern every 21 - 3 x best fort level - L/3 days.
- M: START DAY. O: BUILD ADD_ARMY COUNTER
- Diff: trunc(0.34L) for L/3; timer counts from day 1, not from recruitment. DLL: none.

### Urghat (Hero2) - HERO_SPEC_PRUDENT - `Stronghold/Urghat`
- Text: Spirit/Afterlife set pieces at levels 7, 11, 19, 23, 29. M: LEVEL. O: ART. Diff: exact-level test (skipped if level jumps). DLL: Urghat.cpp (combat).

### Zouleika - HERO_SPEC_EMPIRIC - `Stronghold/Zouleika`
- Text: a random potion (6 kinds, artifacts 204..209) on each level up.
- M: LEVEL. O: ART
- Diff: workaround with a filler pocket artifact added and removed to force the slot. Potion effects are artifact routines (other area). DLL: Zouleika.cpp (combat).

### Kujin (KujinMP) - HERO_SPEC_RESEARCHER - `Stronghold/Kujin`
- Text: Shamans auto-upgraded to Sky Daughters; Goblins that die in combat become Shaman recruits in your Stronghold towns (1 per Goblin, max 1 + L/2 per combat).
- M: POLL COMBAT. O: UPGRADE_ARMY DWELLING READ_BATTLE
- Diff: adds the amount to EVERY town with dwelling 2 (duplication); winner only.
- Extra E: RESEARCHER also has a vanilla level-up effect (0x00B578D3, 25% chance, `Researcher_ChanceToGetExtraRune`; appears to give 5 each of resources 1..4) not in the description. Verify, probably disable. DLL: Kujin.cpp (combat).

No adventure part: Gotai (WAR_LEADER, warcry cost engine), Haggash (IMPREGNABLE), Mukha (STORMCALLER).

## NEUTRAL

### Boss1 - no spec ID - `Neutral/KhaBeleth`
- Text: each week, for each dragon type in army, 20% + 2%/level that one joins.
- M: WEEK. O: ADD_ARMY. Diff: types = Dungeon, Fortress, Preserve tier 7 and Bone/Shadow/Horror dragons. DLL: Boss1.cpp (combat).

No adventure part: Boss2 (SOULHUNTER; text `Neutral/White_Knight` missing).

## Non-specialization hero logic in heroes-manager.lua (also to port or decide)
- `HeroLostBattle`: removes artifacts 200..254 (crystals, potions, Howl markers) from the defeated hero.
- `AIDailyBonus` (exp 75 x turn x difficulty, -750 movement before week 5), `AIWeeklyBonus` (troops per tier), `AIRecruitBonus` (stats + random artifact).
- `HeroLevelUp_<name>` wrappers: only trigger plumbing.

## Porting problems common to many heroes
- Persistent per-hero state that must survive save/load: victory counters (Kyrre, Elleshar, Itil, Brand, Lucretia, Agrael, Gorshak), Yrwanna kill pool and threshold, Minasli revival queue, Raelag spire flag, Ebba rune flags, ShakKarukat last Wyvern day, Ornella remaining pieces, Dougal trained count. Several Lua ones are map-global, not per hero.
- "Town where the hero is recruited" runs at game start and first hire only, and only if the hero is within 1 tile of an own-faction town.
- After-combat routines run for the winner only.
- Weekly routines do not run on week 1; they run on day 1 for all players, daily ones at the start of each player's turn.
- Duel mode reuses start and level-up routines (duel scripts override some).
- Multiplayer: native code must run in the world simulation on every machine with the world's random generator.

## Tallies (heroes using each)
- Active adventure specializations: 79 of 98 hero definitions (67 with a routine in heroes-routines-advmap.lua, 12 covered only by engine/skill/absolute code); 19 have no adventure part. Commented-out or empty routine entries: 0.
- Moments: WEEK 25, COMBAT 21, LEVEL 19, DAY 19, START 18, SKILL 16, PASSIVE 8, POLL 8, VISIT 2, BUTTON 2
- Operations: ADD_ARMY 28, SKILL_GIVE 16, STAT 16, BUILD 15, COUNTER 14, RES 12, DWELLING 12, ART 12, READ_BATTLE 11, UI 9, EXP 9, MOVE 8, OTHER_HEROES 4, MANA 4, REMOVE_ARMY 3, UPGRADE_ARMY 3, DIPLO 2, CARAVAN 2, TRAIN 2, SPELL 2, FOG 1, ARMY_GARRISON 1, WARMACHINE 1, LEVELUP 1
