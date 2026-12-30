# Combat test map

`H5X_CombatTest.h5m` starts a battle by itself, to test combat mechanics (creature abilities, artifacts,
spells, native `AbilityRoutines` …) without playing the adventure map.

## Use

1. Build the map (rebuild it after every change of `CombatTest.lua`):
   ```
   python tools/combattest/build_map.py
   ```
   It writes `H5X_CombatTest.h5m` into `G:\__H5__\H5Xdev\Maps` and `G:\__H5__\heroes-expansion\maps`.
2. Start H5X, single player, map `H5X_CombatTest`, play as **player 1** (human). Any other human slot works too:
   the script takes the first hero of the first human player.
3. About 10 s after the map opens the battle starts. When it ends, the scenario starts again after a short pause,
   until `TEST_BATTLES` (2) battles have
   been fought. Do not retreat: the hero would leave the map.
4. Read `bin\H5.log` (DLL patches, `Effects: ... files registered`, `BallistaCommander: ...`, `CombatActions: ...`) and the game console / `Documents\...\Logs` for
   `[CombatTest]` lines.

The computer players neither move nor hire heroes until day `TEST_AI_RELEASE_DAY` (10).

## Scenarios

Set `TEST_SCENARIO` at the top of `CombatTest.lua` (`ballista`, `treant`, `both`, `genji`, `war`, `axe`, `summon`, `moon`, `dragon`, `sentinel`: pick Haven for player 1, `skills`, `imbue`: pick Preserve, `angel`: pick Haven, `stats` and `spirit`: attack and defense, `morale` and `orcs`: morale (`TEST_HERO = "Sovereign"`), `luck`, `inferno` and `dragonsbane`: luck (`TEST_HERO = "Eruina"`), `creature`: speed, health and initiative, `haven`: pick Haven and set `TEST_HERO`, `preserve`: pick Preserve and set `TEST_HERO`, `fortress`: pick Fortress and set `TEST_HERO`, `academy`: pick Academy and set `TEST_HERO`, `dungeon`: pick Dungeon and set `TEST_HERO`, `necropolis`: pick Necropolis and set `TEST_HERO`, `inferno_heroes`: pick Inferno and set `TEST_HERO`, `stronghold`: pick Stronghold and set `TEST_HERO`, `boss`: `TEST_HERO = "Boss1"`, `adventure` and `adventure_magic`: no battle, adventure map skills: end turns and read the daily values, `after_combat` and `despotism`: after-combat skills, pick Haven for `despotism`, `artifacts_levels`, `artifacts_battles`, `artifacts_days`: see "Artifacts and sets") or add one to `TestScenarios()`:
army, neutral enemy stacks (1 to 4), war machines, artifacts, skills, spells, level ups, stat changes.

## Artifacts and sets

Three scenarios for the adventure map artifacts and sets (expected values are in the comments of `TestScenarios()`).
Every step is announced by a `[CombatTest] ---` line, followed by the hero's values before and after.

- `artifacts_levels` (any faction): the level up artifacts and sets, one level per set. Runs by itself: close the level
  up windows. It ends with the Archangel set worn: try to fly over water or mountains.
- `artifacts_battles` (any faction): four battles, each with its own loadout, for what acts after a victory. Fight them
  (auto combat is fine) and right-click the hero between two battles to see the bonuses of the next one.
- `artifacts_days` (pick **Dungeon**): three heroes (`TEST_PARTNERS`). End turns up to day 9. Walk the first hero until
  no movement is left (Boots), then again (the script levels the hero up: Backpack and Blood Crystals).

`build_map.py` gives player 1 two creature dwellings, one named and one unnamed: Vizir's Cap should pay 1000 gold on
day 8.

## How it works

- The base is `00-test.h5m` (two towns, a random hero in each town at the start). The builder renames the folder,
  points `map.xdb` at `MapScript.xdb` → `CombatTest.lua` and writes the zip with sizes in the local headers
  (a zip with data descriptors is rejected by the game's map list and the editor).
- The map script waits for the mod's start-up (`advmap-manager.lua`, `InitializeArmy`), sets the hero up, then calls
  the engine `StartCombat(hero, nil, stacks, creature1, count1, ...)`: a fight against neutral stacks, with the
  hero as attacker, using the mod's combat scripts.
- It wraps the mod's `CombatResultsHandler` (the trigger is registered by name) to restart the scenario.

## Tested

The `ballista` and `treant` scenarios run in game (2026-12-20): the hero is found, the army is cleaned up, the
battle starts at once and restarts after each fight. `both` has not been run.
