# In-game testing status

What has and has not been checked in game. Patches: see also the `// OK` markers of `init_patches()` (`src/mainH5.cpp`).
Keep this list to what is left to check: remove an item once it is tested. Scenarios are those of the combat test map (`tools/combattest`).

## Combat effects (effect files)

- Heroes **not tested**:
  - Inferno and Stronghold heroes, Boss1: scenarios `inferno_heroes`, `stronghold`, `boss` (Urghat needs an enemy hero). Never run: warcries, Gating at a cell, the Explosion ability, `skip_turn` (Agrael, and Rissa's skipped turn), the Fire Trap casts over units, the ballista's `rangeattack` animation.
  - Zehir, Nathir, Rissa (Academy), Ohtarig / Vayshan (Dungeon), Deirdre (Necropolis), Egil (Fortress), Vinrael, Jenova (Preserve).
  - Una's second area (hero level 10). Damage of the Thane and Flame Lord abilities with Hangvul (tested before the damage flush).
- Changed without a test: Inga's Earth Shatter spellpower (the override never applied), the class checks of Nathir, Rissa and Kaspar.
- Guardian Angel's victory (`on_combat_end_check`) since the mod's combat Lua was deleted.
- The hero cast animation was added during the Necropolis tests: casting heroes of the factions tested before were not replayed with it.
- Skills, artifacts and sets of the combat effects: not replayed since the move to one file per entity. Tested before it: Rage of the Forest, Ballista Commander, Sentinel's Blade, Houndmasters, Elemental Balance, mana restores.

## Stat calculations

- Checked: attack / defense, morale, luck, speed, health, initiative.
- Only compared with the old code, **not tested**: spellpower, caster creatures, mana cost, cast ATB, elemental damage and resistance, spell proof, penetration, immunities, attack damage, abilities, starting rage, the combat start freeze (`UnitSetupHooks`).
- Frost, Bandit and Necropolis sets: never tested.
- Changed since their last test: Captain's Hook grants Wound; spell immunities (Forgotten Ring / Holy Word, Forgetfulness / Berserk on Celestial Justicar Helmet); Orcs set rage; the Sylvan / Dungeon 4-piece spells taught on equip; Chaos Shroud's 66% spell penetration; Academy set rework (cast ATB, casters, health, damage, spellpower).

## Adventure map effects

- Tested: the daily and weekly effects, day / week numbering, save / load, the "Abilities" line of the resource tooltips, war machines, spells of the magic skills, Spiritism's circles, Warriors of the Magma, Onslaught, Leadership with Charisma, War Path, Devotion, War Policy, Despotism.
- To check: hotseat; that perk 219 (Fierce Retaliations, aliased by `func_GetSkillMapping` to the Graduate case) gives no free level; Spiritism's daily mana apart from the game's own.
- Artifacts and sets: **untested** are the battle bonuses of Dwarven Smithy Hammer, Palace Shoes, the Haven set (attack / defense) and Sentinel's Helm (attack / defense), Archangel flight, the 6 piece Saint set, Gear Up, Heroes' Legacy, Mythology, Artificer. The others are tested (scenarios `artifacts_levels`, `artifacts_battles`, `artifacts_days`).
- `ScriptSharedVars.cpp` (`h5x:` script variables shared with the DLL): the test map's counters are tested; a duel map against the computer is not.
- Saves in progress keep the old script grants and get the computed bonuses on top: test on a new game.
- Left as is: a caravan created on the town's gate tile itself (a hero fighting from there) never arrives.
- Skills and artifacts still in the scripts: see `docs/advmap-port/PLAN.md`.
