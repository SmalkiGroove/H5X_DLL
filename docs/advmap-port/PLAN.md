# Porting the adventure map scripts to the DLL

Started 2026-12-24. Rule, as for combat: implement what the in-game description says, with engine hooks; the Lua is
only a hint. Nothing below has been tested in game.

## Size

| Area | Entries | Inventory |
|---|---|---|
| Hero specializations | 79 of 98 heroes act on the adventure map | [heroes](inventory-heroes.md) |
| Skills, perks, artifacts, sets | 107 | [skills and artifacts](inventory-skills-artifacts.md) |
| Towns, map objects, setup, custom buttons | 18 feature groups | [world](inventory-world.md) |
| Duel mode | about 2,340 lines, depends on the shared framework | [world](inventory-world.md) |

No existing effect file covers an adventure part, except Ranleth's experience (`HeroSpecEnlightened.cpp`).

## Framework

Same layout as combat: one file per hero / skill / artifact / set, which registers its combat and adventure effects.

1. **Events** (world simulation, so every machine runs them and multiplayer stays in step).
2. **Actions** (`adventure/`): army, garrison, resources, hero stats, experience, movement, mana, artifacts, spells,
   war machines, dwelling recruits.
3. **Saved state** per hero and per map object (today the engine saves the Lua state).
4. **Messages and yes / no questions.**

### Engine sites

| Moment | Site | Status |
|---|---|---|
| Hero's new day | `func_NewDayHero` `0x00B50470` (hero vtable `+0x224`) | read, its caller not traced |
| Level up | `func_GainLevel` `0x00B575D0` | name only |
| Skill / perk learnt | `func_GainNewPerk` `0x00B57AB0` | read |
| Skill removed | `func_RemoveHeroSkill` `0x00B56050` | name only |
| Engine's own on-learn grants | `func_ApplyStatFromSkill` `0x00B54770` | read, skill IDs not all mapped |
| End of combat (loot, experience, results) | `0x00AF6680` | read; hooked where it records the result (world vtable `+0x1F8`) |
| Saved script variables | `lua_SetGameVar` `0x005DECB0` → `IAdventureMap` `+0x08` table | read, save / load round trip to verify |
| Every Lua trigger | trigger object fired through `func_World_FireTrigger` `0x009902B0` | read |
| Town building built, object visit, hero recruited, message box | | to find |

A yes / no box of the engine answers by running a line of script (`IAdventureMap` `+0x30`), so a DLL Lua function could
receive the answer. Not tried.

## Progress

2026-12-24, **untested in game** (scenarios `adventure` and `adventure_magic` of the combat test map):

- Framework: primary stat events, new day / week and skill applied events, adventure actions, saved values (see
  `CLAUDE.md`).
- Skills ported: Offense, Defense, Learning, Sorcery, Voice, Intelligence, Arcane Excellence, Occultism, Secrets of
  Destruction, Elemental Focus, Imbue Arrow, the three runes, Graduate, Lord of the Undead, Sheer Strength, Battle
  Commander (stats and morale), Reinforcement, Empiricism, Geology, Lung Workout, Infusion. Enlightened is the game's
  own grant, now with 1500 experience.
- Second batch: the four magic schools, Spiritism, Ballistics, First Aid, Stamina (a health stat), Destruction
  Learning's second bonus, Governance's weekly income, Herald of Death's gold, the four Warriors perks (Zehir's double),
  Battle Commander's weekly War Dancers, Defend Us All. Added: level up event; army, war machine, spell teaching and hero
  random actions.
- Heroes: Ranleth's, Hedwig's and Zehir's skill parts, the Spiritism affinities.
- After combat (scenarios `after_combat` and `despotism`): `events::on_after_combat` and the nine skills: Leadership
  (with Charisma, Duncan, Arantir, Bearhide Wraps, Herald of Death), Despotism's bonus, Devotion, Battle Wrath, War
  Policy, Tale Tellers, Spoils of War's artifacts, War Path, Onslaught. Added: next-battle bonus, movement, minor
  artifact, caravan and town recruit actions.
- Artifacts and sets (2026-12-28, **untested in game**): the daily, weekly, level up and after-combat artifacts, Blood
  Crystal, the sets Haven, Enlightenment, Genji, Eldena, Vizir, Warmage, Saint, Archangel and Moon, and the perks Gear
  Up, Heroes' Legacy, Mythology and Artificer. Added: a step event (Boots of the Swift Journey), the flight type
  (Archangel), artifact / luck / resource / level actions.
- Left in the script: the six potions (yes / no box), the Wanderer set (needs Logistics), the Sailor set (boarding may
  empty the movement points without a step), skills: map objects (Estates, Industry, Pathfinding, Haunting), town visit
  (Logistics), custom button (Know Your Enemy). Also not ported:
  Meditation, Absolute Mastery and the racial ultimates (no table entry), Governance's conversion button, the duel mode
  versions.

## Order

1. Framework, proven on a few effects of each kind: new day / week, learn, saved state. Check save / load and hotseat.
2. Skills and perks (also settles the probable double grants below).
3. Artifacts and sets.
4. Hero specializations, faction by faction.
5. After-combat effects may move earlier: 47 entries wait on that one hook.
6. Town buildings and map objects (needs questions to the player).
7. Custom ability buttons.
8. Duel mode: port it, or give it self-contained scripts.

Each ported entry is commented out of its Lua table, as for combat. At the end the mod's `advmap-startup.lua` and
`common.lua` overrides can go, which should also restore vanilla campaign maps that use the vanilla helpers.

## To check or decide

**Double grants** (engine function + script): fixed for Enlightened, Infusion, Lord of the Undead, Sheer Strength,
Battle Commander and Graduate. To check the same way when ported: Exaltation, Witchcraft, Seal of Protection,
Destruction Learning, Defend Us All. To check in game: perk 219 (Fierce Retaliations) is aliased to the Graduate case
of the engine function, so learning it may give a free level.

**Description and script disagree**, to settle when each is ported: Nicolai weekly experience, Ingvar (half level or
0.3 per level), Maahir weekly Knowledge, Razzak ore per Golem, Shadya level interval, Linaas and Kilghan engine
formulas, Ranleth's Spellpower, Time Shift cost, Witch Hut price. Full lists are in the inventories.

**Skills, after porting** (to settle with the user): Spiritism's description says spells "on level up", the script's
rule (kept) gives one every second level; Arcane Excellence promises +25% initiative at combat start, which neither the
script nor the DLL does (the engine not checked).

**After-combat choices**, to confirm: Leadership's caravan goes to the player's first town (the script picks the most
valuable one) and doesn't expire after 7 days (not in the description); a neutral army is any hero-less one of no
player, neutral town garrisons included.

**Artifact choices**, to confirm: the Vizir set gives nothing below an army value of 1000, and only after neutral
fights (the script had no minimum); the Warmage set follows its text (+1 Spellpower and Knowledge, +1 to all per expert
school; the script gave twice as much on Spellpower and Knowledge only); the Archangel set gives the Angel Wings'
effects rather than the artifact; one-time resources (Viking Hatchet and Shield) show no flying sign.

**Script bugs** not to copy: unlimited Rally Flag movement, Bloodstone crystal lost when a hero is in town, Arcane
Sanctuary never resets weekly, Witch Hut stat can be rerolled.
