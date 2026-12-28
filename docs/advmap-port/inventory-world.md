# Adventure map scripts: world features (not hero specialization, skill or artifact effects)

Scripts root: `G:\__H5__\heroes-expansion\game_data\lua\scripts` (paths below are relative to it). Texts: effective mod-over-vanilla texts in the game paks (`G:\__H5__\H5Xdev\data`), sources in `heroes-expansion\game_texts\texts-EN`. Nothing here was tested in game; all findings come from reading the code.

Abbreviations: DoR = day of week; "prompt" = `Prompt` (yes/no box, blocks, AI always gets "no"); "popup" = `Popup` (message box, waits for the player's turn); "fly" = `ShowFlyingSign`.

---------------------------------------------------------------------

## 1. Framework (game setup and event dispatch)

### 1.1 Script loading (`advmap-startup.lua`, `advmap-manager.lua`)
- Startup: `dofile` alias, events/config/common, `console_size 9999`, `game_writelog 1`, `LOG_LEVEL = 5`, constants, aliases, then the manager, which loads 5 script groups (one `sleep(1)` each) and `duel.lua` on the duel map.
- `BlockGame()` / `UnblockGame()` around initialization.
- `Init()`: `GetDate(DAY) == 1` runs the initializers (towns, heroes, convertibles, map objects, duel); otherwise `startThread(LoadedGame_GameVars)`, **a function that is defined nowhere**.
- Needs `RemoveMapScriptCheck.cpp` (DLL) to run on maps without a script. A native port does not.

### 1.2 What `advmap-startup.lua` adds or replaces against vanilla (a2p1 version)
| Item | Vanilla | Mod |
|---|---|---|
| Creature / spell / artifact / skill / feat constants | in the file and `common.lua` | removed; redefined with other names in `game/*.lua`, loaded later by the manager (threaded, so map scripts run before them) |
| `createAdvmapAliases()` | names, GiveExpToLevel, Exists, Get/SetObjectPos, CreateMob, GenerateMobs, KillMobs, CalcAverageTier, SetLight, SetCombatLight, ShowFlyMessage, Trigger, ExecConsoleCommand, GiveArtifact | only Trigger, ExecConsoleCommand, GetResource, SetResource |
| `doFile("/scripts/advmap-common.lua")` | loaded (SetPlayerStartResource, IsInDungeon, IsPlayerHeroesInRegion, ResetObjectFlashlight, Get*CreaturesCount, PlayVoiceover, GiveExp) | **removed**; only GiveExp, GetPlayerFilter redefined |
| `IsAIPlayer` | returns 1 / 0 | returns boolean |
| `IsHumanPlayer` | engine | Lua override |
| added | | `HasArtifact`, `LogThreadError`, config / common includes |
| kept | | SyncCommand / MakeSyncCommandCallback / MessageBox / QuestionBox / cut scene / dialog scene wrappers |

`common.lua` **replaces** vanilla (15 KB to 3 KB): adds `log`, trunc, round, ceil, power, sign, abs, min, max, length, contains, insert, faction / difficulty / war machine ids, `close_file`; drops `WaitForTutorialMessageBox`, EASY/NORMAL/HARD..., vanilla CREATURE_ / SPELL_ ids. `town-startup.lua` is vanilla minus `doFile common.lua` (nothing of value). `config.lua` = log level. `texts.lua` = id to text file tables (resources, attributes, factions, war machines, artifacts): native code uses the DB names instead.

Consequence: vanilla campaign maps that use `advmap-common.lua` helpers or vanilla constant / alias names are likely broken today. Deleting the mod's `advmap-startup.lua` and `common.lua` restores them.

### 1.3 New day (`NewDayTrigger`, NEW_DAY_TRIGGER)
Order: TURN+1; on DoR 1: WEEKS+1, weekly map object resets; daily map objects; tavern heroes and factions; for each active player: daily resource table reset, weekly handler (hero/skill/artifact weekly routines per hero, AIWeeklyBonus, weekly town buildings), daily handler (**waits until the player is current**, then per hero: hero/skill/artifact daily, AIDailyBonus, daily town buildings, `WatchPlayer`); caravan countdown. Does not fire on day 1, so no daily effects the first day.

### 1.4 `WatchPlayer(player)` polling loop (every 10 steps, about 2 s, while the player is current) - workaround
- Detects "hero's move points dropped to 0 without moving": cancels Boots of Swift Journey, then, if the hero has Meditation and mana rose: Meditation (XP = 50 x mana regained), else "digging" (`ActivateDigging` is empty).
- Runs continuous hero / skill / artifact routines and `TownBuildTrigger`.
- A new loop is started every day for every player (and once at setup).
- Native: hooks on the Dark Ritual / Meditation cast, on building construction, on the relevant events. No polling.

### 1.5 Combat results (`CombatResultsHandler`, COMBAT_RESULTS_TRIGGER)
Winner hero: WON_BATTLES+1, after-combat hero/skill/artifact routines, LAST_BATTLES = TURN, ONGOING_BATTLES cleared. No loser hero: after-combat town buildings. Loser hero: `HeroLostBattle`: **removes artifacts 200-254 from the winner** (blood crystals, artificier items, potions, placeholders), including ones the winner already owned (so looted consumables cannot be kept, but own ones are lost too). No description text. Native: filter them out of the loot transfer.

### 1.6 Hero add / remove (PLAYER_ADD_HERO / REMOVE_HERO, players 1-8)
First recruit (owner == 0): bind level up and skill triggers, skill and hero "start" routines, magic guild bonus, AIRecruitBonus, `MakeHeroReturnToTavernAfterDeath(hero,1,0)`, WON/LAST = 0. Comeback: rebind triggers and magic guild bonus only. Removal: unbind.
Level up: one global function per hero name (`HeroLevelUp_*`, `advmap/handlers/heroes-manager.lua`) because the trigger passes no argument - workaround; a native level-up hook replaces about 140 lines.
Skill added / removed (`skills-manager.lua`): runs the skill's start routine, then the grants below.

### 1.7 Ultimate / Absolute mastery grant (`advmap/handlers/skills-manager.lua`)
- Ultimate (all heroes): sum of racial perk masteries >= 3 and at least 4 common skills with all 3 perk ranks: give the racial ultimate. Fly "Ultimate skill unlocked !".
- Absolute mastery (listed heroes only, a specialization): racial skill + perks total 6: give PERK_ABSOLUTE_MASTERY. Fly "Absolute skill granted !".
- State: ABSOLUTE_MASTERIES[hero]. Native: hook on skill learnt; state is just "has the skill".

---------------------------------------------------------------------

## 2. Game setup

### 2.1 Starting hero setup (`InitializeHeroes`)
Per active player: DIFFICULTY_MULTIPLIER = 1 + 0.5*difficulty for AI, 1 for humans; starting bonus; all tavern factions disabled, then the factions of starting heroes enabled; per hero: starting army, triggers, start routines, magic guild bonus, return-to-tavern after death, owner / won / last-battle. Then `UpdateTavernHeroes`, and `WatchPlayer` (not in duel).

### 2.2 Starting armies (`advmap/handlers/starting-armies.lua`)
- `STARTING_ARMIES`: per-faction default (3 stacks, tiers 1-3) plus per-hero overrides (about 50 heroes); duplicated entries make separate stacks.
- Applied only if the army is "empty" (no creature, or exactly 1 creature in slot 1), so map-designed armies are kept. Counts x difficulty multiplier (rounded). With the army start bonus, stacks are merged.
- Moments: game start; every new day for every non-neutral hero who is not alive (tavern pool) with an empty army.
- No single description text (hero texts may mention their army).
- Workarounds: engine forbids an empty army, so the placeholder creature 180 is added and removed; daily re-fill of the tavern pool. Native: set the army when the hero is created / enters the tavern pool (or in data, except for the difficulty scaling and bonus).

### 2.3 Starting bonus (`StartingBonus`, `advmap/advmap-utils.lua`)
Descriptions (`UI/MPWait/PlayersList/Item/bonus*.txt`):
- "Major artifact": "Random major artifact from your faction set"
- "Gold and resources": "+5 to all resources +5000 Gold"
- "More starting army": "+20 tier 1, +11 tier 2, +6 tier 3, +3 tier 4, +1 tier 5"

The script guesses the chosen bonus from resource amounts (gold mod 10000 > 1 = gold bonus; wood..gem not multiple of 10 = army; else artifact) and corrects what the engine gave: tops gold to +5000 and +5 of each resource; or removes the odd amount and sets PLAYER_ARMY_BONUS (later: 2^(5-i)+5-i per tier i=1..5 x multiplier, added to the faction stack or base creature); or removes the first artifact found (ids 1-199) from the first hero and gives a random major artifact of set faction+10. Entirely a workaround: natively read the chosen bonus where the engine applies it. Note the army bonus also applies to every later tavern hero who receives a starting army while owned by that player (`PLAYER_ARMY_BONUS[player]`; pool heroes have player 0, so in practice only starting heroes).
Depends on the computer resources of `DefaultStats.xdb` (gold 50001 etc., which the guess treats as "not the gold bonus").

### 2.4 Tavern rules (`towns-manager.lua`, `advmap-utils.lua`)
- Each town's tavern only offers heroes of the town's faction (`SetupTownTavern`: at start and on conversion).
- A player may hire factions of his starting heroes; every new day the factions of owned towns are added (never removed).
- No description. Engine ops: AllowHeroHiringByRaceInTown, AllowPlayerTavernRace. Native: filter in the tavern roll.

### 2.5 Town registry (`InitializeMapTowns`)
- Computes each town's entrance tile from passability (heuristic - workaround; the engine knows it), records faction, main town per player (first found), building levels, magic guild level per player, binds OBJECT_CAPTURE per town.
- AI at difficulty > 1: Grail built in the main town at game start. No description.
- `CheckMainTown` is never called, so the main town is never updated after capture; `FindMainTown` (value of buildings) is only used by it. Main town is used by the Leadership caravan destination.

### 2.6 AI bonuses (`heroes-manager.lua`) - no description (difficulty tooltip only says it adjusts "computer AI and players' starting bonus")
Difficulty > 0, AI only:
- On recruit (not for starting heroes): +difficulty to each primary stat, random artifact of class = difficulty (minor / major / relic).
- Daily per hero: +75 x TURN x difficulty XP; -750 movement while WEEKS < 5 (a handicap).
- Weekly per hero: tiers 1..min(WEEKS,7): trunc(0.5 x (WEEKS-1) x (8-tier) x difficulty) creatures.
Plus starting army x(1+0.5*difficulty), the Grail above, and DefaultStats computer resources.

---------------------------------------------------------------------

## 3. Town buildings (`advmap/routines/towns-routines-advmap.lua`)
Dispatch by faction x 100 + building id: BUILT (from polling), DAILY / WEEKLY (owner's new day / week), AFTER_COMBAT (battle without a losing hero).

| Building | Description (short) | Trigger | Operations / UI | State | Differences, bugs |
|---|---|---|---|---|---|
| Magic Guild 1-5 (all factions) | "Gives +N Spellpower and Knowledge to all heroes" | built, capture, conversion, hero recruited | base SP and KN changed by the sum of guild levels of owned towns, mana +10 per point | PLAYER_MAGIC_GUILD_LEVEL, HERO_MAGIC_GUILD_BONUS | Permanent base stat edits (workaround: compute as a stat bonus, then no state). Stacks over towns (text does not say). Level cached per town, updated only by polling. Dead / dismissed heroes keep the stats until rehired |
| Watch Tower (Preserve) | more movement for nearby sylvan heroes, 1000 within 10 tiles down to 0 at 50; reveals 50 tiles when built | built (reveal), daily | OpenCircleFog r=50; Preserve heroes only: 1000 if in town or d<=10, else 25 x (40-i), same floor | none | Movement given in 25-point drips as the hero spends it, to exceed the cap (workaround). Towns that start with the building are not revealed |
| Wolf Kennel (Haven) | "2 Wolves per day"; demons, orcs, undead left in town feed them: +7 wolves per (count / weekly growth), skeletons double | daily | garrison stacks removed from a hard-coded id list, wolves = 2 + round(7 x sum) added to garrison | none | List omits wyverns and Avatar of Death. No UI |
| Eternal Suffering Stick (Inferno) | daily gold 0.1 x N x T x 2^(T-1) for demons available for recruit | daily | reads dwelling counts of base creatures, gives gold | none | matches |
| Dragon Tombstone (Necro) | each day 10% + 1%/week + 1%/10 skeletons (cap 50%) of a Bone Dragon; then 10% + 1%/10 ghosts of a Spectral Dragon | daily | random(0,1000), add dragon to garrison | none | Code also adds 0.1%/week to the spectral chance (not in text). Fails silently if garrison is full |
| Alchemy Lab (Academy) | Artificier hero garrisoned: non-Academy, non-neutral creatures become resources and potions at day start; value n x 2^(tier-1), +10% per mastery; 1 gold/pt, wood/ore 20, rare 40, potion 100 | daily | remove stacks, give resources and potions 204-206 | none | Random loop may over-award (total goes negative). Could try to empty the army. No UI (silent) |
| Bloodstone (Dungeon) | "Blood Crystal each week." | weekly; town visit | artifact 200 to the hero in town, else stored until a visit; popup `Buildings/Bloodstone.txt` | Var_Bloodstone_Count[town] | **Bug: with a hero already in town the week's crystal is lost** (visit routine reads a count that was not incremented) |
| Beacon of Souls (Necro) | all neutral Necropolis monsters revealed; when an *enemy* hero defeats one, your nearest Necro hero gets XP by number and tier | built (reveal once), after combat | fog r=2 per monster by type name; XP = trunc(0.25 x died x 2^tier) of necro creatures on the losing side; fly `BeaconOfSouls.txt` | none | Winner not checked (owner's own kills and garrison defeats count). Reveal list misses Skeleton Archer / Warrior, Vampire Lord, Lich Master, Avatar; one-time only. "Necro hero" = has Necromancy skill |
| Chamber of Arcane (Dungeon) | +1 Knowledge to all heroes | native (`HallOfIntrigue` patch in `TownBuildingTweaks.cpp`) | - | - | already native |

Town visit (`TownVisitTrigger`, via the convertible touch override below, owner's own town only): Logistics last visited town (skill), Bloodstone delivery, two hero specializations. Native: one town-visit hook.
Capture (`ObjectCaptureHandler`): moves magic guild levels between players, forgets Logistics' last visited town.
Built detection (`TownBuildTrigger`): compares cached levels every 2 s, +1 per pass - workaround for a missing "building built" trigger.

---------------------------------------------------------------------

## 4. Map objects (`advmap/handlers/mapobjects-triggers.lua`)
Common workaround: object disabled with `SetObjectEnabled(obj,nil)` + touch trigger; for AI players `NoOverrideAI` re-enables it and replays the vanilla interaction (so **AI gets the vanilla effect, humans the mod effect**, though texts are changed for everyone). Native: patch the object's visit code; weekly / per-hero visit state can probably reuse the engine's own visited flags.
Weekly reset (`WeeklyMapObjects`): witch huts, temples, war academies only.

| Object | Effective description | Implemented behaviour | UI | State | Notes |
|---|---|---|---|---|---|
| Witch Hut | weekly, a brew in exchange for "mercury" | random stat per visit; 3 of Crystal/Mercury/Sulfur/Gem (Att/Def/SP/Kn) for +2 stat, +5000 XP, all movement lost; once per week per hut (any player) | prompt, popups `WitchHut*.txt` | Var_WitchHutVisited[obj] | Text says mercury only; prompt says unavailable "regardless of your choice" but refusing does not close it, so the stat can be rerolled |
| Temple | XP to all player heroes once per week, amount grows every week | 10 x (WEEKS+10)^2 to all of the visiting player's heroes; once per week per temple | fly `Temple*.txt` | Var_TempleVisited | ok |
| Tattered Flag (rally) | "Restore all of the hero movement points" | +9999 movement, no limit | fly | none (Var_RallyFlagVisited unused) | **Unlimited revisits = infinite movement** |
| Tavern | "Teleports the hero to the nearest town to sober up" | prompt, lose all movement, teleport to nearest own town entrance (floor weighted) | prompt `Tavern.txt` | none | Replaces vanilla tavern hiring; AI gets nothing (prompt returns no, no NoOverrideAI). Movement loss not stated |
| War Academy | once per week, +1 lowest primary stat and a war machine if needed | per hero per week; ballista, else tent, else ammo cart; -500 movement | prompt, popups | Var_WarAcademyVisited[obj][hero] | ok (movement cost only in the prompt) |
| Tomb of the Warrior | +1 Att/Def, +3000 XP, once per hero | same | fly when visited | Var_TombOfTheWarriorVisited[obj][hero] | ok; no message on success |
| Idol of Fortune | "random battle bonus every day to the last hero who visited it" (prompt lists +10% HP, +6 Att, +6 Def, +3 Ini, +2 Speed, +2 Morale, +2 Luck) | one random GiveHeroBattleBonus on visit; re-rolled next morning only if the hero fought the previous day (bonus lasts until a battle) | popup `IdolOfFortune.txt` | Var_IdolOfFortuneVisited[obj]=hero, LAST_BATTLES | A new visitor does not remove the old hero's current bonus |
| Seer Hut | "reveal enemy heroes, in exchange for Gold" | prompt, 5000 gold, fog r=2 around every enemy hero once | prompt, popup | none | **Replaces vanilla quest Seer Huts** (quest maps broken) |
| Mother Earth Shrine (nomads shaman) | creatures not of hero's faction become recruits in town | non-faction non-neutral stacks become base creature recruits of same tier in a hero-faction town that has the dwelling | prompt, popup with count | none | Stacks with no matching dwelling stay. Could try to empty the army |
| Arcane Sanctuary (Fortuitous Sanctuary) | "Once per week ... first visiting hero an unknown spell of the lowest possible circle that he can learn" | circles 1-2 free, 3-5 need school mastery 1-3; random unknown spell of the lowest circle | popups `ArcaneSanctuary*.txt` | Var_FortuitousSanctuaryVisited | **Never reset weekly** (once per game). Visited popup says "for a hero this week" |
| Neutral monsters | - | every monster stack not next to a gate is disabled and touched by script, only to record where the fight happens (ONGOING_BATTLES, used by the Leadership caravan) | - | ONGOING_BATTLES, MAP_GATES | Pure workaround: a native combat-result hook knows the position. Remove entirely (it also alters how all monsters behave) |

---------------------------------------------------------------------

## 5. Town and dwelling conversion (`advmap/handlers/town-conversion.lua`; Governance ability)
- Texts: Governance "Gives hero the ability to convert towns and dwellings"; ability "Conversion: convert a building to the equivalent of his/her faction"; prompts `Abilities/ConvertTown.txt` ("Existing building will be lost"), `ConvertDwelling.txt`, `HeroNotInConvertible.txt`, `Resources/xNotEnough*.txt`.
- All towns, tier 1-3 dwellings and military posts (tier 5) are disabled with a touch trigger (also for AI), re-enabled, interacted, disabled again on each visit (workaround).
- Eligible: human player, Governance, object already owned by him, other faction. Then custom ability 4 is enabled until the hero moves (polling thread).
- Cost: town 20 wood, 20 ore, 10000 gold; dwelling 3 x tier wood and ore, 1000 x tier gold.
- Operations: TransformTown (+ tavern, registry, magic guild level, building cache) or ReplaceDwelling.
- State: MAP_CONVERTIBLES[obj] = {faction,tier} (derivable from the object), HERO_IN_CONVERTIBLE[hero] (transient).
- Caveat: the code assumes TransformTown keeps no tracked building; surviving buildings would later be seen as "newly built".

---------------------------------------------------------------------

## 6. Custom hero abilities (`advmap/handlers/custom-abilities.lua`, CUSTOM_ABILITY_TRIGGER)
Engine buttons "Script_Abilities/Custom1-4"; enabled with ControlHeroCustomAbility.
| # | Name | Description | Behaviour | Notes |
|---|---|---|---|---|
| 1 | Script Ability 1 | "." | debug info window | never enabled; delete |
| 2 | Know Your Enemy (CunningOfTheWoods perk) | "creatures in his army that are not Sylvan or neutral ... exchanged into Experience" | needs >= 100 movement, costs 100; XP = count x 2^(tier+2); removes stacks | no confirmation; could try to empty the army; formula and cost not in text |
| 3 | Time Shift (Rissa) | ability: "Requires mana equal to 3.5% of the movement points"; specialization: "(5% - 0.1% per hero level)" | cost = round(0.001 x points x (51 - level)) i.e. 5.1% - 0.1%/level; **all** remaining movement is added to **each** other hero of the player; disabled until next day; fly InsufficientMana | **texts disagree**; specialization text says "transfers", not copied to each |
| 4 | Conversion | see section 5 | | |

Meditation / digging (`ActivateMeditation`, detected by WatchPlayer): skill effect, only the detection mechanism is world-level.

---------------------------------------------------------------------

## 7. Caravans
Created by the Leadership after-battle skill routine (CreateCaravan from battle position to main town). World part: `CaravanCountdown` on each new day removes the caravan object after 7 days (CURRENT_CARAVANS, NB_CARAVAN). Native: still needs an expiry list in the save, unless caravans are replaced by a delayed delivery.

---------------------------------------------------------------------

## 8. Duel mode (`duel.lua`, `duel/*.lua`) - separate
- Detected by the object `DUEL_START`; DUEL_MODE = difficulty. Size about 2340 lines (duel 360, heroes 757, skills 511, artifacts 365, mapobjects 256, armies 94) plus `texts-duel-*` and `H5X_Duel.h5m`.
- Two-player arena game: stages Start, Setup, Adventure (limited days, Dolmens give levels, border guard keys bought with gold, artifact fountains, huts), Staging, Castle, Battle, End; per-hero / skill / artifact stage effects; prepared town recruits; many popups and prompts.
- Depends on: the advmap framework (level up and skill triggers, start routines, `advmap-utils`, `game/*.lua`, `texts.lua`, map object helpers such as `Trigger_FortuitousSanctuary`, `NoOverrideAI`, the `Var_*Visited` tables), named map objects, and it patches routine tables to disable regular effects. Disables daily / weekly / continuous routines, after-combat routines, town registry and object overrides.
- Porting consequence: it cannot stay in Lua unchanged if the shared routine tables and helpers disappear. Either port it too or give it its own self-contained scripts.

---------------------------------------------------------------------

## 9. Persistent state of the whole advmap script
The engine saves the Lua state and triggers with the game. A native port needs its own save storage (the DLL has none today) or must derive the values.

| Variable | Meaning | Native |
|---|---|---|
| TURN, WEEKS | own counters | engine date |
| DIFFICULTY, DIFFICULTY_MULTIPLIER, NB_HUMAN, FIRST_PLAYER | setup | derive |
| HEROES[h].owner | "already initialized" | **persist** (per hero) or tie to hero creation |
| PLAYER_ARMY_BONUS | chosen start bonus | derive from setup or persist |
| MAP_TOWNS, MAP_TOWN_BUILDINGS, FACTION_TOWN_BUILDINGS, MAP_GATES | caches | not needed |
| PLAYER_MAIN_TOWN | first town at start | persist or recompute |
| PLAYER_MAGIC_GUILD_LEVEL, HERO_MAGIC_GUILD_BONUS | guild bonus bookkeeping | not needed with a computed stat bonus |
| ONGOING_BATTLES | battle position | not needed |
| WON_BATTLES, LAST_BATTLES | per hero | **persist** (specs, Idol) |
| Var_WitchHutVisited, Var_TempleVisited, Var_WarAcademyVisited, Var_TombOfTheWarriorVisited, Var_IdolOfFortuneVisited, Var_FortuitousSanctuaryVisited | object visits | **persist** (or engine visited flags) |
| MAP_CONVERTIBLES, HERO_IN_CONVERTIBLE | conversion | derive / transient |
| Var_Bloodstone_Count | pending crystals per town | **persist** |
| CURRENT_CARAVANS, NB_CARAVAN | caravan expiry | **persist** |
| ABSOLUTE_MASTERIES | granted | derive (has skill) |
| HERO_SKILL_BONUSES[h][1..n] | bonuses applied to base stats by skills | not needed with computed bonuses |
| PLAYER_RESPONSE, DAILY_RESOURCES | transient / dead (never paid: PlayerDailyResources does not exist) | drop |
| Routine state (other areas): Var_Dougal_TrainCount, Var_Ebba_RunicSpells, Var_EaglesReviving, Var_Yrwanna_Corpses, Var_BloodCrystal_Corpses, Var_Raelag_DragonSpire, Var_Ornella_FrostLordSet, Var_ShakKarukat_LastWyvernDay, Var_BootsOfSwiftJourneyCheck, Var_StaffLyreVictories, Var_PendantLyreVictories, Var_FortuneBandOfTheSaint_Victories, Var_MoonLevelUp, Var_PlayerPathfinders, Var_LastVisitedTown, Var_DespotismBonus, Var_SpoilersVictories | effects | mostly **persist** |
| Duel: DUEL_* (stages, days, levels, recruits, ranks, Commander shrine) | duel | with duel |

No SetGameVar / GetGameVar is used by these scripts.

## 10. Shared functions still needed by map scripts after a port
- Simplest: ship vanilla `advmap-startup.lua` / `common.lua` (remove the mod overrides).
- Map scripts that use mod names still need the constant tables `game/*.lua` (CREATURE_, ARTIFACT_, SKILL_ / PERK_, SPELL_, H_) - e.g. `maps/Maps/Multiplayer/A1S1/MapScript.lua` uses SKILL_COURAGE / RUNELORE / ARCANISM / ARTIFICIER; `H5X_DLL\tools\combattest\CombatTest.lua` uses CREATURE_, ARTIFACT_, PERK_, H_, STAT_, WAR_MACHINE_ and **wraps `CombatResultsHandler`** (needs another way to restart). `S4/mapscript.lua` needs vanilla only; M6 is empty.
- If mod constants stay, load them **before** the map script (today they are not).
- Console / debug helpers in `advmap-utils.lua` (hero, RevealMap, GiveArtfset, MovePoints, LvUp, ListObjects) and `createAdvmapAliases` GetResource / SetResource: optional.
- DLL Lua additions (GiveResource, TakeAwayResource, AddObjectDwellingCreatures, garrisoned heroes in GetPlayerHeroes, random) become unused by the mod; their command posting code is reusable natively.

## 11. Engine operations needed natively
Events: new day / week (world and per-player turn start), hero recruited / removed, level up, skill learnt, building built, town captured, town / object visit, combat result, custom ability pressed, game start, tavern pool fill.
Actions: change hero base stats / XP / movement / mana, computed stat bonus, add / remove creatures (hero, garrison), dwelling recruits, resources, give / remove artifacts, teach spell, war machine, battle bonus, teleport, fog reveal, build / upgrade building, transform town, replace dwelling, tavern race filters, caravan, grant skill, enable custom ability button.
UI: yes/no question per player with a callback, message box, flying sign, formatted texts with parameters (message box commands not yet reverse engineered on the DLL side, from what `H5X_DLL\src` and its rules show).
Constraints: must run in the world simulation (network / hotseat run the script per machine today, deterministic); questions are asynchronous; random draws from the world's generator; AI needs its own answer for every question.
