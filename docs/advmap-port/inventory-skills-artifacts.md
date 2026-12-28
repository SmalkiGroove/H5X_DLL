# Adventure map inventory: skills, perks, artifacts, artifact sets

Sources: G:\__H5__\heroes-expansion\game_data\lua\scripts\advmap (routines, handlers), advmap-manager.lua; texts G:\__H5__\heroes-expansion\game_texts\texts-EN; native G:\__H5__\H5X_DLL\src. Engine claims come from Ghidra decompilation of H5X.exe and are not tested in game.

## Legend
Moments: L = skill learned / game start / hero recruited; D = new day; W = new week; U = level up; C = after combat (winner only); P = continuous polling (10 sleeps); E = artifact equipped (all artifact and set routines also require equipped/active at their moment); B = custom ability button; V = town visit; M = movement reaches zero.

Ops: STAT primary stat; LUCKMOR luck/morale; XP; MANA (incl. above max); MP movement; BATTLEBONUS next-battle bonus; RES resources/gold; SPELL teach/know spell; ART artifact or war machine give/remove/count; ARMY hero army query/add/remove; GARRISON creatures on map object; CARAVAN; RECRUIT town/dwelling stock; MAPOBJ enumerate towns/mines/dwellings, buildings; POS positions/distance/tiles; FOG; TELEPORT; SKILL grant/query skill; UI prompt/flying sign; BUTTON custom ability; CRESULT combat result (armies, losses, tiers); LEVEL level up; BOAT; HEROES list player heroes; RNG; STATE per-hero/player state that must survive save/load.

## Cross-cutting findings
- Scheduling: the weekly handler of every player runs at the new-week moment; the daily handler waits for the player to be current. Day 1 fires neither (start = L). Duel mode skips new day.
- The engine already grants part of several skills when learned (func_ApplyStatFromSkill 0x00B54770): 79 Enlightened KN+2/XP+1000; 81 Infusion SP+2 and +100 (field 0x158); 87 Exaltation SP+4; 101 Lord of Undead KN+1; 115 Battle Commander ATK+2 + War Dancers; 119 Witchcraft SP+2 + spell; 131 Seal of Protection DEF+2; 140 Graduate level up; 146 Destruction Learning KN+2 + spell; 181 Defend Us All DEF+2 + goblins; 186 Sheer Strength DEF+2 + HP. Stat indices (0 DEF, 1 ATK, 2 KN, 3 SP) are inferred from consistency with the texts.
- That function switches on func_GetSkillMapping(skill) (0x00875410), which sends 208-220 to old cases: 219 (Fierce Retaliations) goes to Graduate's level-up case; 212 (Devotion) to Intelligence's. Check 219 in game.
- Useful native hooks: 0x00B54770 (skill learned), func_NewDayHero 0x00B50470 (per-hero new day: mana regen, Goblin Support), gold production 0x00B4E100 (Estates, gold artifacts, Horn), func_GetHeroMovementPoints 0x00B4DD40. The DLL has no day / week / level-up / after-combat events yet (only events::on_equip). LuaAdvmapFunctions.cpp has native add-resource, add-dwelling-creatures and hero list.
- Not in these tables but related: hero specs inside skill routines (Hedwig, Ranleth, Wyngaal, Zehir, Duncan, Arantir, Spiritism affinities); Witchcraft has no table entry (DoSkillsRoutine_Start only re-gives it, a no-op; engine does the effect).
- Removal: RemoveHeroSkill just reruns the start routine with the passed mastery; whether removing a skill reverts its stats depends on that value (likely not; unverified).
- Commented-out table entries: 0. Dead code: Routine_ArtifactRunicWar (in no table), the Archangel toggle table. DAILY_TRIGGER_ARTFSETS_ROUTINES is empty. artifacts-manager.lua is empty.

## Skills and perks (62 entries)

### SKILL_OFFENCE (6)
- Text: +1 Attack every 7/6/5 levels; +melee damage [game_texts/texts-EN/Text/Game/Skills/Common/Offence/1/Description.txt]
- When: L,U | Ops: STAT,STATE
- Lua vs text: Lua: +1 every (8 - mastery) levels, matches. Damage part is engine.
- Native: engine for damage; stat part none

### SKILL_DEFENSE (7)
- Text: +1 Defense every 7/6/5 levels; -melee damage taken [game_texts/texts-EN/Text/Game/Skills/Common/Defence/1/Description.txt]
- When: L,U | Ops: STAT,STATE
- Lua vs text: Lua: +1 every (8 - mastery) levels, matches. Hero spec H_HEDWIG doubles the gain.
- Native: engine for damage

### SKILL_LEARNING (3)
- Text: +1 Knowledge every 7/6/5 levels; +5/10/15% XP [game_texts/texts-EN/Text/Game/Skills/Common/Learning/1/Description.txt]
- When: L,U | Ops: STAT,STATE
- Lua vs text: Lua: +1 every (8 - mastery) levels, matches. H_RANLETH doubles. XP % is engine. Engine vanilla random-stat gain is disabled by the DLL.
- Native: patches/EnlightenmentStats.cpp removes vanilla stats

### SKILL_SORCERY (8)
- Text: +1 Spellpower every 7/6/5 levels; faster casting [game_texts/texts-EN/Text/Game/Skills/Common/Sorcery/1/Description.txt]
- When: L,U | Ops: STAT,STATE
- Lua vs text: Lua: +1 every (8 - mastery) levels, matches. 
- Native: engine for cast interval

### SKILL_VOICE (187)
- Text: +1 Spellpower every 7/6/5 levels; battlecries delay less [game_texts/texts-EN/Text/Game/Skills/Common/Voice/1/Description.txt]
- When: L,U | Ops: STAT,STATE
- Lua vs text: Lua: +1 every (8 - mastery) levels, matches. 
- Native: combat part not checked

### SKILL_LIGHT_MAGIC (11)
- Text: Allows Light spells of circle 3/4/5 and teaches a random one instantly; better spells [game_texts/texts-EN/Text/Game/Skills/Common/LightMagic/1/Description.txt]
- When: L | Ops: SPELL,RNG,STATE
- Lua vs text: Lua teaches one random spell of tier mastery+2.
- Native: engine for spell efficiency

### SKILL_DARK_MAGIC (10)
- Text: Allows Dark spells of circle 3/4/5 and teaches a random one instantly; better spells [game_texts/texts-EN/Text/Game/Skills/Common/DarkMagic/1/Description.txt]
- When: L | Ops: SPELL,RNG,STATE
- Lua vs text: Lua teaches one random spell of tier mastery+2.
- Native: engine for spell efficiency

### SKILL_NATURAL_MAGIC (12)
- Text: Allows Nature spells of circle 3/4/5 and teaches a random one instantly; better spells [game_texts/texts-EN/Text/Game/Skills/Common/NaturalMagic/1/Description.txt]
- When: L | Ops: SPELL,RNG,STATE
- Lua vs text: Lua teaches one random spell of tier mastery+2.
- Native: engine for spell efficiency

### SKILL_DESTRUCTIVE_MAGIC (9)
- Text: Allows Destructive spells of circle 3/4/5 and teaches a random one instantly; better spells [game_texts/texts-EN/Text/Game/Skills/Common/DestructiveMagic/1/Description.txt]
- When: L | Ops: SPELL,RNG,STATE
- Lua vs text: Lua teaches one random spell of tier mastery+2. Destructive texts of all 3 levels say "third circle" (text bug).
- Native: engine for spell efficiency

### SKILL_ARTIFICIER (17)
- Text: Creature equipment of level 1-3; hero gains Crafted Artifact V1, upgraded to V2, V3; rank 4 halves creation price [game_texts/texts-EN/Text/Game/Skills/Unique/Artificer/1/Description.txt]
- When: L | Ops: ART,STATE
- Lua vs text: Gives artifacts 201-203; upgrade = remove old + give new, only if the old one is still owned. HeroLostBattle strips artifacts 200-254 from the winner (workaround). Half price is not in Lua (engine, unverified).
- Native: none

### SKILL_SPIRITISM (253)
- Text: Learn spells of any school on level up, up to circle 3/4/5; +10/20/30 mana per day [game_texts/texts-EN/Text/Game/Skills/Unique/Spiritism/1/Description.txt]
- When: L,U,D | Ops: SPELL,MANA,RNG,STATE
- Lua vs text: Lua: one spell per new rank on learning (affinity school at odd level, else any); every even level a random spell of tier <= mastery+2 (affinity school except multiples of 4). Affinities are hero specs (Karukat nature, Haggash any, Mukha destructive, Urghat dark, Zouleika light, Kujin any). TeachHeroRandomSpell indexes SPELLS_BY_SCHOOL[1..3*(tier-1)], an odd mapping to check.
- Native: none

### SKILL_LOGISTICS (1)
- Text: +5% movement per rank; +10% weekly production of T1 / T1-2 / T1-3 in the last visited town [game_texts/texts-EN/Text/Game/Skills/Common/Logistics/1/Description.txt]
- When: W,V | Ops: RECRUIT,MAPOBJ,POS,STATE
- Lua vs text: Lua does not use 10%: fixed 5/3/2 creatures * factor(fort level, grail) * (1 + Recruitment), base creature of the town faction. Fallback: closest town. Crown of Leader doubles Recruitment; spec Wyngaal +5% per level.
- Native: patches/HeroMovement.cpp covers the movement %

### SKILL_GOVERNANCE (250)
- Text: Weekly 1000 gold (rank 2500, 5000) and 1/2/3 of faction silo resource; can convert towns and dwellings [game_texts/texts-EN/Text/Game/Skills/Common/Governance/1/Description.txt]
- When: L,W,B | Ops: RES,BUTTON,MAPOBJ,UI,STATE
- Lua vs text: Matches. Cape of Kings: +1000 gold, +1 resource. Conversion is CUSTOM_ABILITY_4 (town: 20 wood, 20 ore, 10000 gold; dwelling: 3*tier wood/ore, 1000*tier gold).
- Native: none

### SKILL_LEADERSHIP (5)
- Text: After defeating a neutral army, 10/15/20% of defeated troops join in a caravan [game_texts/texts-EN/Text/Game/Skills/Common/Leadership/1/Description.txt]
- When: C | Ops: CARAVAN,CRESULT,ARMY,POS,STATE
- Lua vs text: Fraction 0.05+0.05*mastery+0.01*bonus (Charisma, Bearhide +10, Duncan +level, Arantir +50 for undead; Herald converts to undead). Uses starting counts of the loser; applies against heroes too (text: neutral only); needs ONGOING_BATTLES (map-object fights); caravan to main town, removed after 7 days by a manual countdown.
- Native: none

### SKILL_DESPOTISM (252)
- Text: After battles, temporary bonus to highest primary stat: +1/2/3 plus 1 per 1000/800/600 creatures; troops -1 morale [game_texts/texts-EN/Text/Game/Skills/Common/Despotism/1/Description.txt]
- When: C | Ops: STAT,ARMY,STATE
- Lua vs text: Matches. Lua removes the previous bonus then adds the new one (delayed thread).
- Native: skills/Despotism.cpp covers -1 morale only

### PERK_ESTATES (29)
- Text: 250 + 25 gold per owned resource building or dwelling per day [game_texts/texts-EN/Text/Game/Skills/Common/Governance/Estates/Description.txt]
- When: D | Ops: RES,MAPOBJ
- Lua vs text: Lua gives only the 25 per building (x2 with Crown of Leader). The 250 base is engine (gold production function 0x00B4E100).
- Native: engine for base 250

### PERK_GEOLOGY (33)
- Text: More gold/resources found on map; +1 ore per day [game_texts/texts-EN/Text/Game/Skills/Common/Governance/Geology/Description.txt]
- When: D | Ops: RES
- Lua vs text: Ore matches; the "finds more" part is not in Lua (engine, unverified).
- Native: none

### PERK_INDUSTRY (80)
- Text: Doubles production of mines within 10 tiles at start of day [game_texts/texts-EN/Text/Game/Skills/Common/Governance/Industry/Description.txt]
- When: D | Ops: RES,MAPOBJ,POS
- Lua vs text: Adds one production of each owned mine at distance^2 < 100, same floor only; Cape of Kings removes range but keeps the floor test. Dwarven warren = random resource 0..5.
- Native: none

### PERK_LUNG_WORKOUT (179)
- Text: +1 mana per level per day [game_texts/texts-EN/Text/Game/Skills/Common/Voice/LungWorkout/Description.txt]
- When: D | Ops: MANA
- Lua vs text: Matches.
- Native: none

### PERK_HERALD_OF_DEATH (102)
- Text: Neutral joiners (incl. Leadership caravans) become undead; +1 gold per day per skeleton [game_texts/texts-EN/Text/Game/Skills/Unique/Necromancy/HeraldOfDeath/Description.txt]
- When: D,C | Ops: RES,ARMY
- Lua vs text: Gold = skeletons + archers + warriors: matches. Only the caravan path transforms; ordinary neutral joins are not handled in Lua.
- Native: none

### PERK_WARRIORS_OF_THE_MAGMA (241)
- Text: Summon Elementals always gives Fire; weekly Fire elementals join the army [game_texts/texts-EN/Text/Game/Skills/Common/NaturalMagic/WarriorsOfTheMagma/Description.txt]
- When: W | Ops: ARMY
- Lua vs text: 10 + week number (x2 for spec Zehir); text gives no amount.
- Native: skills/ElementalWarriors.cpp (and patch) covers the summon type only

### PERK_WARRIORS_OF_THE_SEA (243)
- Text: Summon Elementals always gives Water; weekly Water elementals join the army [game_texts/texts-EN/Text/Game/Skills/Common/NaturalMagic/WarriorsOfTheSea/Description.txt]
- When: W | Ops: ARMY
- Lua vs text: 10 + week number (x2 for spec Zehir); text gives no amount.
- Native: skills/ElementalWarriors.cpp (and patch) covers the summon type only

### PERK_WARRIORS_OF_THE_SKY (244)
- Text: Summon Elementals always gives Air; weekly Air elementals join the army [game_texts/texts-EN/Text/Game/Skills/Common/NaturalMagic/WarriorsOfTheSky/Description.txt]
- When: W | Ops: ARMY
- Lua vs text: 10 + week number (x2 for spec Zehir); text gives no amount.
- Native: skills/ElementalWarriors.cpp (and patch) covers the summon type only

### PERK_WARRIORS_OF_THE_MOUNTAIN (242)
- Text: Summon Elementals always gives Earth; weekly Earth elementals join the army [game_texts/texts-EN/Text/Game/Skills/Common/NaturalMagic/WarriorsOfTheMountain/Description.txt]
- When: W | Ops: ARMY
- Lua vs text: 10 + week number (x2 for spec Zehir); text gives no amount.
- Native: skills/ElementalWarriors.cpp (and patch) covers the summon type only

### PERK_WAR_PATH (177)
- Text: +250 movement per victory; +2 Attack/Defense first battle of each day, +500 movement after winning it [game_texts/texts-EN/Text/Game/Skills/Common/Logistics/PathOfWar/Description.txt]
- When: D,C | Ops: BATTLEBONUS,MP,STATE
- Lua vs text: The +250 per victory is NOT implemented (and not found in engine movement function). Bonus is given once by a flag and only re-armed after a fight, so "each day" relies on it persisting.
- Native: none

### PERK_ONSLAUGHT (224)
- Text: Bonus speed and initiative for the first combat of each day [game_texts/texts-EN/Text/Game/Skills/Common/Training/Onslaught/Description.txt]
- When: L,D,C | Ops: BATTLEBONUS,STATE
- Lua vs text: +1 speed, +2 initiative, same flag pattern.
- Native: none

### PERK_HAUNTING (110)
- Text: Capturing an enemy mine puts Ghosts in its garrison (amount by week); all your mines produce new Ghosts weekly [game_texts/texts-EN/Text/Game/Skills/Unique/Necromancy/HauntMine/Description.txt]
- When: W | Ops: GARRISON,MAPOBJ
- Lua vs text: Lua gives Manes (5 + 2*week), weekly only: the on-capture part is missing; confirm which creature "Ghosts" means.
- Native: none

### PERK_DEFEND_US_ALL (181)
- Text: +2 Defense; weekly remove 1 Goblin for 10 Warriors and 1 Slayer [game_texts/texts-EN/Text/Game/Skills/Unique/DemonicRage/DefendUsAll/Description.txt]
- When: W | Ops: ARMY
- Lua vs text: Weekly matches. Lua gives no Defense: engine on-learn case gives it, plus a one-time goblin gift that the text does not mention.
- Native: engine 0x00B54770: DEF+2 and goblins

### PERK_INFUSION (81)
- Text: +1 Spellpower; each week +50 temporary mana above maximum [game_texts/texts-EN/Text/Game/Skills/Unique/Artificer/Infusion/Description.txt]
- When: L,W | Ops: STAT,MANA,STATE
- Lua vs text: Lua also gives +50 mana on learning. Engine on-learn case also gives SP+2 and +100 (field 0x158), so the total is likely SP+3 vs +1 (verify in game). Over-max mana is done by a temporary +Knowledge hack.
- Native: engine 0x00B54770 (extra grant)

### PERK_REINFORCEMENT (226)
- Text: Attack and Defense +1 at learning and each week (per text) [game_texts/texts-EN/Text/Game/Skills/Common/Combat/GetStronger/Description.txt]
- When: L,W | Ops: STAT,STATE
- Lua vs text: Matches.
- Native: none

### PERK_EMPIRICISM (225)
- Text: 500 + 5% XP at learning and each week [game_texts/texts-EN/Text/Game/Skills/Common/Combat/GetWiser/Description.txt]
- When: L,W | Ops: XP,STATE
- Lua vs text: Matches.
- Native: none

### PERK_GEAR_UP (221)
- Text: Random minor artifact from faction set or a neutral set; weekly 400 gold per minor artifact equipped [game_texts/texts-EN/Text/Game/Skills/Common/Governance/GearUp/Description.txt]
- When: L,W | Ops: ART,RNG,RES,STATE
- Lua vs text: Pool = set faction+10 or sets >= 20, special == 0 (set-less artifacts excluded). Gift once per hero.
- Native: none

### PERK_HEROES_LEGACY (222)
- Text: Random major artifact from faction set or a neutral set; weekly 600 gold per major artifact equipped [game_texts/texts-EN/Text/Game/Skills/Common/Governance/HeroesLegacy/Description.txt]
- When: L,W | Ops: ART,RNG,RES,STATE
- Lua vs text: Pool = set faction+10 or sets >= 20, special == 0 (set-less artifacts excluded). Gift once per hero.
- Native: none

### PERK_MYTHOLOGY (223)
- Text: Random relic artifact from faction set or a neutral set; weekly 800 gold per relic artifact equipped [game_texts/texts-EN/Text/Game/Skills/Common/Governance/Mythology/Description.txt]
- When: L,W,D | Ops: ART,RNG,RES,STATE
- Lua vs text: Pool = set faction+10 or sets >= 20, special == 0 (set-less artifacts excluded). Gift once per hero. Cape of Kings makes the gold daily (run from the artifact routine).
- Native: none

### PERK_BATTLE_COMMANDER (115)
- Text: +2 Attack and Defense, +1 Morale; War Dancers join now and weekly [game_texts/texts-EN/Text/Game/Skills/Unique/Avenger/ForestGuardEmblem/Description.txt]
- When: L,W | Ops: STAT,LUCKMOR,ARMY,STATE
- Lua vs text: Lua: DEF+2, morale+1, weekly 19 + week dancers. ATK+2 and the immediate dancers come from the engine.
- Native: engine 0x00B54770: ATK+2 + dancers; patches/PerkCreatureGiftFix.cpp fixes the join

### PERK_INTELLIGENCE (25)
- Text: +4 Knowledge [game_texts/texts-EN/Text/Game/Skills/Common/Learning/Intelligence/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: 4*mastery; H_RANLETH x1.5. Engine on-learn case 0x19 recomputes max mana (check the vanilla Intelligence multiplier is off).
- Native: none

### PERK_ARCANE_EXCELLENCE (155)
- Text: +3 Spellpower, +25% initiative at combat start [game_texts/texts-EN/Text/Game/Skills/Common/Sorcery/ArcaneExcellence/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Stat matches; initiative part is not in Lua and not found in the DLL.
- Native: none

### PERK_GRADUATE (140)
- Text: +2 Knowledge and an additional level up [game_texts/texts-EN/Text/Game/Skills/Common/Sorcery/Graduate/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Lua gives only Knowledge; the level up is the engine on-learn case.
- Native: engine 0x00B54770: level up

### PERK_OCCULTISM (40)
- Text: Spellpower bonus (+5) and mana regeneration [game_texts/texts-EN/Text/Game/Skills/Common/Sorcery/Mysticism/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: +5 SP; rest engine.
- Native: none

### PERK_SECRETS_OF_DESTRUCT (147)
- Text: +4 Spellpower; negates enemy magic disruption [game_texts/texts-EN/Text/Game/Skills/Common/DestructiveMagic/SecretsOfDestruct/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Stat matches.
- Native: patches/SecretsOfDestruct.cpp covers the disruption

### PERK_ELEMENTAL_FOCUS (230)
- Text: +1 Spellpower; elemental spells use 10% less ATB [game_texts/texts-EN/Text/Game/Skills/Common/DestructiveMagic/ElementalFocus/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Stat matches.
- Native: skills/ElementalFocus.cpp covers ATB

### PERK_IMBUE_ARROW (66)
- Text: +1 Spellpower; arrows can carry spells [game_texts/texts-EN/Text/Game/Skills/Unique/Avenger/ImbueArrow/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Matches.
- Native: engine for imbue

### PERK_FINE_RUNE (154)
- Text: +1 Knowledge (plus its rune rule) [game_texts/texts-EN/Text/Game/Skills/Unique/Runelore/FineRune/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Matches.
- Native: engine for runes

### PERK_REFRESH_RUNE (152)
- Text: +1 Knowledge (plus its rune rule) [game_texts/texts-EN/Text/Game/Skills/Unique/Runelore/RefreshRune/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Matches.
- Native: engine for runes; engine on-learn also teaches the refresh ability

### PERK_GREATER_RUNE (153)
- Text: +1 Knowledge (plus its rune rule) [game_texts/texts-EN/Text/Game/Skills/Unique/Runelore/StrongRune/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Matches.
- Native: engine for runes

### PERK_LORD_OF_UNDEAD (101)
- Text: +3 Spellpower and Knowledge; Necromancy +10% [game_texts/texts-EN/Text/Game/Skills/Unique/Necromancy/LordOfUndead/Description.txt]
- When: L | Ops: STAT,STATE
- Lua vs text: Lua SP+3, KN+2; engine on-learn gives KN+1, total matches.
- Native: engine 0x00B54770: KN+1

### PERK_SHEER_STRENGTH (186)
- Text: +2 Attack and Defense; +20% health [game_texts/texts-EN/Text/Game/Skills/Unique/DemonicRage/Bodybuilding/Description.txt]
- When: L | Ops: STAT,BATTLEBONUS,STATE
- Lua vs text: Lua gives only ATK +2*mastery; DEF+2 is the engine on-learn case. Health not in Lua (engine HP notification seen, value unverified).
- Native: engine 0x00B54770: DEF+2, HP

### SPEC_ENLIGHTENED (79)
- Text: +2 Knowledge and +1500 XP [game_texts/texts-EN/Text/Game/Skills/Unique/Invocation/Enlightened/Description.txt]
- When: L | Ops: STAT,XP,STATE
- Lua vs text: Engine on-learn case already gives KN+2 and XP+1000: likely granted twice (+4 KN, +2500 XP). Verify in game.
- Native: engine 0x00B54770 (HeroSpecEnlightened.cpp is a different spec)

### PERK_BALLISTICS (23)
- Text: Manual Ballista; free Ballista, restored after battles if destroyed [game_texts/texts-EN/Text/Game/Skills/Common/WarMachines/Ballista/Description.txt]
- When: L | Ops: ART
- Lua vs text: GiveHeroWarMachine at rank 1 (op is war machine). Restore-after-battle is not in Lua (engine, unverified).
- Native: none

### PERK_ANATOMY (22)
- Text: (First Aid) Manual tent; free First Aid Tent, restored after battles [game_texts/texts-EN/Text/Game/Skills/Common/WarMachines/FirstAid/Description.txt]
- When: L | Ops: ART
- Lua vs text: Same as Ballistics.
- Native: none

### PERK_PATHFINDING (19)
- Text: -50% rough terrain penalty; neutral towns revealed, or their vision radius increased [game_texts/texts-EN/Text/Game/Skills/Common/Logistics/Pathfinding/Description.txt]
- When: L | Ops: FOG,MAPOBJ,STATE
- Lua vs text: Opens fog radius 10 + 5*(pathfinders of the player) on towns neutral at that moment; positions from a hand-made MAP_TOWNS table.
- Native: engine for penalty

### PERK_KNOW_YOUR_ENEMY (114)
- Text: +10% Avenger critical chance; exchange non-Sylvan creatures for XP [game_texts/texts-EN/Text/Game/Skills/Unique/Avenger/CunningOfTheWoods/Description.txt]
- When: L,B | Ops: BUTTON,ARMY,XP,MP
- Lua vs text: CUSTOM_ABILITY_2: non-Preserve non-neutral stacks become XP count*2^(tier+2), costs 100 movement, no confirmation.
- Native: crit part not checked

### PERK_STAMINA (88)
- Text: Army creatures +10% HP permanently [game_texts/texts-EN/Text/Game/Skills/Common/Defence/Stamina/Description.txt]
- When: L,C | Ops: BATTLEBONUS
- Lua vs text: Emulated by a +10% HP next-battle bonus re-given after each fight (workaround). Should be a native health calculation.
- Native: none

### PERK_DESTRUCTION_LEARNING (146)
- Text: +2 Knowledge and a random destructive spell of circle 1-3; another +2 once all are known [game_texts/texts-EN/Text/Game/Skills/Common/DestructiveMagic/DestructionLearning/Description.txt]
- When: P | Ops: STAT,SPELL,STATE
- Lua vs text: Lua only polls for the second +2 (first 6 destructive spells known). The first +2 and the spell are the engine on-learn case.
- Native: engine 0x00B54770: KN+2 + spell

### PERK_BATTLE_WRATH (213)
- Text: After losing creatures, +2 Attack and Initiative for next battle [game_texts/texts-EN/Text/Game/Skills/Common/Despotism/BattleWrath/Description.txt]
- When: C | Ops: BATTLEBONUS,CRESULT
- Lua vs text: Matches.
- Native: none

### PERK_WAR_POLICY (214)
- Text: 20% of same-faction losses added to your towns recruits [game_texts/texts-EN/Text/Game/Skills/Common/Despotism/WarPolicy/Description.txt]
- When: C | Ops: CRESULT,RECRUIT,MAPOBJ
- Lua vs text: Every town with the dwelling receives the full amount (multiplies with town count); base creature only.
- Native: none

### PERK_DEVOTION (212)
- Text: Gain XP from losses after won battles [game_texts/texts-EN/Text/Game/Skills/Common/Despotism/Devotion/Description.txt]
- When: C | Ops: CRESULT,XP
- Lua vs text: 5 * level * sum(died * 2^tier); formula not in text.
- Native: none; engine aliases 212 to the Intelligence on-learn case (harmless)

### PERK_TALETELLERS (97)
- Text: Allied heroes gain XP from your victories [game_texts/texts-EN/Text/Game/Skills/Common/Leadership/TaleTellers/Description.txt]
- When: C | Ops: CRESULT,HEROES,XP
- Lua vs text: 67% of defeated army strength to every other own hero; rate not in text.
- Native: none

### PERK_SPOILS_OF_WAR (129)
- Text: Gold and resources by hiring cost of killed creatures; random minor artifact every 10 victories [game_texts/texts-EN/Text/Game/Skills/Common/Logistics/SpoilsOfWar/Description.txt]
- When: C | Ops: ART,RNG,CRESULT,RES,STATE
- Lua vs text: Lua implements only the artifact; gold/resources part not in Lua (engine, unverified).
- Native: none

### PERK_MEDITATION (71)
- Text: Adventure ability: spend the day for XP and full mana, only at start of day [game_texts/texts-EN/Text/Game/Skills/Common/Learning/Meditation/Description.txt]
- When: P,B | Ops: XP,MANA,STATE
- Lua vs text: Ability is engine; Lua detects it by polling (movement 0, no move, mana up) and adds 50 XP per mana gained.
- Native: engine ability

### PERK_ABSOLUTE_MASTERY (93)
- Text: Upgrades the primary racial skill to rank 4 (granted automatically) [game_texts/texts-EN/Text/Game/Skills/Innates/Absolute/Description.txt]
- When: L | Ops: SKILL,UI,STATE
- Lua vs text: Granted when base + racial perk ranks = 6, only for a hard-coded hero list (Duncan, Isabel, Talanar, Melodia, Ingvar, Ebba, Theodorus, Raelag, Sinitar, Xerxon, Raven, Nymus, Orlando, Telsek).
- Native: patches/PendantOfMastery.cpp reads it; grant none

### Racial ultimate (no single skill)
- Text: Ultimate skill granted with 3 racial perks and 4 common skills each with 3 perks [scripts/advmap/handlers/skills-manager.lua (grant rule; no text used)]
- When: L | Ops: SKILL,UI
- Lua vs text: CheckForUltimate runs on every skill add.
- Native: none

## Artifacts (33 entries)

### ARTIFACT_POTION_OF_ENLIGHTENMENT (204)
- Text: Mana 30 + 10% of total (may exceed max); XP 1000 + 2% [game_texts/texts-EN/Text/Game/Artifacts/PotionOfEnlightenment/Description.txt]
- When: P,E | Ops: ART,UI,XP,MANA
- Lua vs text: Polled; yes/no prompt shown while equipped; AI never drinks; consumed. Mana = 30 + Knowledge (ignores max-mana bonuses).
- Native: none (XDB stats only)

### ARTIFACT_POTION_OF_POWER (205)
- Text: +1 Spellpower [game_texts/texts-EN/Text/Game/Artifacts/PotionOfPower/Description.txt]
- When: P,E | Ops: ART,UI,STAT
- Lua vs text: Polled; yes/no prompt shown while equipped; AI never drinks; consumed. Matches.
- Native: none (XDB stats only)

### ARTIFACT_POTION_OF_STAMINA (206)
- Text: +2000 movement this turn [game_texts/texts-EN/Text/Game/Artifacts/PotionOfStamina/Description.txt]
- When: P,E | Ops: ART,UI,MP
- Lua vs text: Polled; yes/no prompt shown while equipped; AI never drinks; consumed. Drips +50 while below 1000 movement (workaround).
- Native: none (XDB stats only)

### ARTIFACT_POTION_OF_VISION (207)
- Text: Reveal around hero and all opponents buildings [game_texts/texts-EN/Text/Game/Artifacts/PotionOfVision/Description.txt]
- When: P,E | Ops: ART,UI,FOG,MAPOBJ,POS
- Lua vs text: Polled; yes/no prompt shown while equipped; AI never drinks; consumed. Also reveals own buildings and every hero.
- Native: none (XDB stats only)

### ARTIFACT_POTION_OF_TELEPORTATION (208)
- Text: Teleport to random place until end of turn [game_texts/texts-EN/Text/Game/Artifacts/PotionOfTeleportation/Description.txt]
- When: P,E | Ops: ART,UI,TELEPORT,POS,RNG,STATE
- Lua vs text: Polled; yes/no prompt shown while equipped; AI never drinks; consumed. Thread waits for the turn to end then moves back.
- Native: none (XDB stats only)

### ARTIFACT_POTION_OF_SKILL (209)
- Text: Raise a known non-expert skill [game_texts/texts-EN/Text/Game/Artifacts/PotionOfSkill/Description.txt]
- When: P,E | Ops: ART,UI,SKILL
- Lua vs text: Polled; yes/no prompt shown while equipped; AI never drinks; consumed. Order: first common, then Spiritism, then racial (not a choice, not random).
- Native: none (XDB stats only)

### ARTIFACT_ENDLESS_POUCH_OF_GOLD (29)
- Text: 250 gold per day; two merge into Sack of Gold at start of day [game_texts/texts-EN/Text/Game/Artifacts/EndlessPouchOfGold/Description.txt]
- When: D | Ops: ART,RES
- Lua vs text: Lua only merges, and only if at least one pouch is equipped. Gold is engine.
- Native: engine gives 250 (0x00B4E100)

### ARTIFACT_SACRED_SEED (97)
- Text: 0-3 wood per day, sometimes 1000 XP [game_texts/texts-EN/Text/Game/Artifacts/SacredSeed/Description.txt]
- When: D | Ops: RES,XP,RNG
- Lua vs text: Matches (XP 5 in 21).
- Native: none (XDB stats only)

### ARTIFACT_FORTUNE_PICKAXE (98)
- Text: 0-3 ore per day, sometimes a crystal or gem [game_texts/texts-EN/Text/Game/Artifacts/FortunePickaxe/Description.txt]
- When: D | Ops: RES,RNG
- Lua vs text: Matches.
- Native: none (XDB stats only)

### ARTIFACT_HORN_OF_PLENTY (92)
- Text: Some random resource each day, large amount once in a while [game_texts/texts-EN/Text/Game/Artifacts/HornOfPlenty/Description.txt]
- When: D | Ops: RES,RNG
- Lua vs text: Lua only does the jackpot (1 in 11, 0..10 of each resource). The daily weekday-based resource is the engine vanilla effect.
- Native: engine daily part (0x00B4E100)

### ARTIFACT_CAPE_OF_KINGS (31)
- Text: +2 Morale; Governance +1000 gold +1 resource; Industry no range limit; Mythology gold daily [game_texts/texts-EN/Text/Game/Artifacts/CapeOfKings/Description.txt]
- When: D,W | Ops: RES
- Lua vs text: Daily run gives Mythology gold except on day 1 (weekly covers it); other effects live in the skill routines.
- Native: none (XDB stats only)

### ARTIFACT_BOOTS_OF_THE_SWIFT_JOURNEY (24)
- Text: +1 Def; +15% land movement; after using all movement on a day without battle, refresh 1000 [game_texts/texts-EN/Text/Game/Artifacts/BootsOfTheSwiftJounrey/Description.txt]
- When: D,P,C,M | Ops: MP,STATE
- Lua vs text: Thread polls and refills below 100 movement (text: all used); cancelled by a fight or by the movement-zero watcher.
- Native: patches/HeroMovement.cpp covers +15%

### ARTIFACT_ROBE_OF_THE_MAGISTER (44)
- Text: Daily XP from Knowledge, half to other heroes [game_texts/texts-EN/Text/Game/Artifacts/RobeOfTheMagister/Description.txt]
- When: D | Ops: XP,HEROES
- Lua vs text: 150*KN to wearer, 75*KN to others.
- Native: none (XDB stats only)

### ARTIFACT_DWARVEN_SMITHY_HAMMER (181)
- Text: +3 Attack and Defense first battle of each day [game_texts/texts-EN/Text/Game/Artifacts/DwarvenSmithyHammer/Description.txt]
- When: D | Ops: BATTLEBONUS
- Lua vs text: Re-given daily; check whether unused bonuses stack or persist.
- Native: none (XDB stats only)

### ARTIFACT_BLOOD_CRYSTAL (200)
- Text: +1 weekly Blood Witches in Dungeon towns; +250 movement and 10 mana on level up; +250 XP per day [game_texts/texts-EN/Text/Game/Artifacts/BloodCrystal/Description.txt]
- When: D,W,U | Ops: ART,XP,RECRUIT,MP,MANA,MAPOBJ
- Lua vs text: Not in the tables: counts every copy in the inventory. Matches.
- Native: none

### ARTIFACT_MAGISTERS_SANDALS (150)
- Text: +1 Knowledge each week [game_texts/texts-EN/Text/Game/Artifacts/MagistersSandals/Description.txt]
- When: W | Ops: STAT
- Lua vs text: Matches (permanent).
- Native: none (XDB stats only)

### ARTIFACT_VIZIRS_CAP (127)
- Text: +500 gold per external dwelling weekly [game_texts/texts-EN/Text/Game/Artifacts/VizirsCap/Description.txt]
- When: W | Ops: RES,MAPOBJ
- Lua vs text: Matches (T1-T3 and military posts).
- Native: none (XDB stats only)

### ARTIFACT_VIZIRS_SCIMITAR (145)
- Text: +10 weekly production of T1 and T2 in towns [game_texts/texts-EN/Text/Game/Artifacts/VizirsScimitar/Description.txt]
- When: W | Ops: RECRUIT,MAPOBJ
- Lua vs text: Uses the hero faction base creature even in other-faction towns.
- Native: none (XDB stats only)

### ARTIFACT_BACKPACK_OF_THE_OPEN_ROAD (135)
- Text: Restore movement on level up [game_texts/texts-EN/Text/Game/Artifacts/BackpackOfTheOpenRoad/Description.txt]
- When: U | Ops: MP
- Lua vs text: +9999 movement.
- Native: none (XDB stats only)

### ARTIFACT_SENTINELS_HELM (120)
- Text: Temporary +2 Attack, Defense, Morale after level up [game_texts/texts-EN/Text/Game/Artifacts/SentinelsHelm/Description.txt]
- When: U | Ops: BATTLEBONUS
- Lua vs text: Matches.
- Native: none (XDB stats only)

### ARTIFACT_HELM_OF_THE_WARMAGE (167)
- Text: Learn a new spell on level up, tier by hero level [game_texts/texts-EN/Text/Game/Artifacts/HelmOfTheWarmage/Description.txt]
- When: U | Ops: SPELL,RNG
- Lua vs text: Tier <= min(2 + trunc(0.2*level), 5).
- Native: none (XDB stats only)

### ARTIFACT_ELDENAS_RED_SCARF (103)
- Text: +10 tier 1 creatures of your faction on level up, doubling every month [game_texts/texts-EN/Text/Game/Artifacts/EldenasRedScarf/Description.txt]
- When: U | Ops: ARMY
- Lua vs text: Matches; joins an existing stack of the tier, else the base creature.
- Native: none (XDB stats only)

### ARTIFACT_ELDENAS_RED_COAT (108)
- Text: +8 tier 2 creatures of your faction on level up, doubling every month [game_texts/texts-EN/Text/Game/Artifacts/EldenasRedCoat/Description.txt]
- When: U | Ops: ARMY
- Lua vs text: Matches; joins an existing stack of the tier, else the base creature.
- Native: none (XDB stats only)

### ARTIFACT_ELDENAS_CIRCLET (104)
- Text: +6 tier 3 creatures of your faction on level up, doubling every month [game_texts/texts-EN/Text/Game/Artifacts/EldenasCirclet/Description.txt]
- When: U | Ops: ARMY
- Lua vs text: Matches; joins an existing stack of the tier, else the base creature.
- Native: none (XDB stats only)

### ARTIFACT_SENTINELS_BOOTS (121)
- Text: Temporary +2 Morale and +500 movement after a lossless victory [game_texts/texts-EN/Text/Game/Artifacts/SentinelsBoots/Description.txt]
- When: C | Ops: BATTLEBONUS,MP,CRESULT
- Lua vs text: Matches.
- Native: none (XDB stats only)

### ARTIFACT_RING_OF_THE_UNREPENTANT (70)
- Text: +1 mana per creature lost after battle [game_texts/texts-EN/Text/Game/Artifacts/RingOfTheUnrepentant/Description.txt]
- When: C | Ops: MANA,CRESULT
- Lua vs text: Winner only.
- Native: none (XDB stats only)

### ARTIFACT_DEATH_KNIGHT_BOOTS (155)
- Text: Movement and XP after victory by enemy strength [game_texts/texts-EN/Text/Game/Artifacts/DeathKnightBoots/Description.txt]
- When: C | Ops: MP,XP,CRESULT
- Lua vs text: 10% of strength (sum died*2^tier) for each.
- Native: none (XDB stats only)

### ARTIFACT_VIKING_HATCHET (191)
- Text: Gold by defeated army strength [game_texts/texts-EN/Text/Game/Artifacts/VikingHatchet/Description.txt]
- When: C | Ops: RES,CRESULT
- Lua vs text: 4% of strength.
- Native: none (XDB stats only)

### ARTIFACT_VIKING_SHIELD (111)
- Text: Wood and ore by defeated army strength [game_texts/texts-EN/Text/Game/Artifacts/VikingShield/Description.txt]
- When: C | Ops: RES,CRESULT,RNG
- Lua vs text: 0.0016*strength split randomly.
- Native: none (XDB stats only)

### ARTIFACT_PALACE_SHOES (158)
- Text: Random temporary bonuses after each victory (luck, morale, +3 att/def, +6% HP, +2 init, +1 speed) [game_texts/texts-EN/Text/Game/Artifacts/PalaceShoes/Description.txt]
- When: C | Ops: BATTLEBONUS,RNG
- Lua vs text: Picks by a mod-7 trick (1-2 bonuses); count not stated in text.
- Native: none (XDB stats only)

### ARTIFACT_PENDANT_OF_THE_LYRE (173)
- Text: Every 4 victories: 1000 + 1% XP [game_texts/texts-EN/Text/Game/Artifacts/PendantOfTheLyre/Description.txt]
- When: C | Ops: XP,STATE
- Lua vs text: Counter per hero, counts only while equipped.
- Native: none (XDB stats only)

### ARTIFACT_STAFF_OF_THE_LYRE (171)
- Text: Every 4 victories: +1 lowest primary stat [game_texts/texts-EN/Text/Game/Artifacts/StaffOfTheLyre/Description.txt]
- When: C | Ops: STAT,STATE
- Lua vs text: Same counter pattern.
- Native: none (XDB stats only)

### ARTIFACT_FORTUNE_BAND_OF_THE_SAINT (112)
- Text: +1 Luck permanently every 20 victories while equipped [game_texts/texts-EN/Text/Game/Artifacts/FortuneBandOfTheSaint/Description.txt]
- When: C | Ops: LUCKMOR,STATE
- Lua vs text: Same counter pattern.
- Native: none (XDB stats only)

## Artifact sets (12 entries)

Set piece counts: IHero +0x328, exposed by patches/ArtfsetExpand.cpp. Lua requires faction neutral or matching.

### ARTFSET_HAVEN_4PC
- Text: Victory grants troops Attack/Defense bonus for next battle, by defeated strength (Haven: Angels Encourage) [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/1/4.txt]
- When: C | Ops: BATTLEBONUS,CRESULT
- Lua vs text: trunc(0.001*strength). Also active at 6 pieces.
- Native: sets/HavenSet.cpp: Encourage; ArtfsetHaven.cpp: 6pc morale

### ARTFSET_SAINT_4PC
- Text: Resurrect half of creatures lost at end of battles [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/20/4.txt]
- When: C | Ops: ARMY,CRESULT
- Lua vs text: trunc(half) per stack; winner only.
- Native: none

### ARTFSET_SAINT_6PC
- Text: Resurrect all creatures lost [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/20/6.txt]
- When: C | Ops: ARMY,CRESULT
- Lua vs text: BUG: 4pc and 6pc both run with 6 pieces = 150%.
- Native: none

### ARTFSET_VIZIR_4PC
- Text: After defeating a neutral army, artifact valued by its strength; none below threshold [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/15/4.txt]
- When: C | Ops: ART,RNG,CRESULT
- Lua vs text: No minimum threshold (always at least minor), applies to any opponent; >9999 major, >99999 relic.
- Native: none

### ARTFSET_GENJI_4PC
- Text: Enemy stack killed: +100% ATB and 10+level mana, may exceed max; excess becomes XP after battle [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/12/4.txt]
- When: C | Ops: MANA,XP,CRESULT
- Lua vs text: Max assumed = 10*Knowledge (ignores max-mana bonuses); 100 XP per point.
- Native: sets/GenjiSet.cpp: combat part only

### ARTFSET_ENLIGHTEN_4PC
- Text: +2 lowest primary stat on level up [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/10/4.txt]
- When: U | Ops: STAT
- Lua vs text: Matches.
- Native: none

### ARTFSET_ELDENA_3PC
- Text: New T4 and T5 creatures of your faction on level up [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/13/3.txt]
- When: U | Ops: ARMY
- Lua vs text: 4 T4 and 2 T5 in month 1, doubling monthly (amounts not in text).
- Native: none

### ARTFSET_WARMAGE_5PC
- Text: Level up: +1 SP and Knowledge, +1 to all primary stats per expert magic school [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/17/5.txt]
- When: U | Ops: STAT,SKILL
- Lua vs text: Lua: gain = 1 + 2 per expert school, applied to SP and Knowledge only; no Attack/Defense.
- Native: none

### ARTFSET_MOON_4PC
- Text: A free extra level on every level up [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/24/4.txt]
- When: U | Ops: LEVEL,STATE
- Lua vs text: LevelUpHero with an every-other-call flag as recursion guard.
- Native: none

### ARTFSET_WANDERER_2PC
- Text: Doubles the Logistics weekly production bonus [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/22/2.txt]
- When: W | Ops: RECRUIT,MAPOBJ,POS
- Lua vs text: Runs the Logistics routine a second time.
- Native: none

### ARTFSET_SAILOR_3PC
- Text: Infinite movement while sailing [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/23/3.txt]
- When: P | Ops: BOAT,MP
- Lua vs text: +1000 movement every poll while in a boat (workaround).
- Native: none

### ARTFSET_ARCHANGEL_5PC
- Text: Gain Angel Wings (+10 all attributes, fly over obstacles) [G:/__H5__/heroes-expansion/game_texts/texts-EN/Text/Game/Artfsets/21/5.txt]
- When: E | Ops: ART
- Lua vs text: DEAD CODE: TOGGLE_TRIGGER_ARTFSETS_ROUTINES is never dispatched, so nothing grants the wings from Lua.
- Native: none

## Tally
Moments (entries using each): L 40, C 26, W 21, D 18, U 17, P 10, E 7, B 3, V 1, M 1

Engine operations (entries using each): STATE 48, STAT 28, RNG 17, ART 17, RES 17, ARMY 16, CRESULT 16, XP 13, MAPOBJ 12, BATTLEBONUS 10, UI 9, MP 9, MANA 8, SPELL 7, POS 6, RECRUIT 5, SKILL 4, BUTTON 2, LUCKMOR 2, FOG 2, HEROES 2, CARAVAN 1, GARRISON 1, TELEPORT 1, LEVEL 1, BOAT 1
