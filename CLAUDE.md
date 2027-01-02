# H5X_DLL — Claude Code guide

Runtime-patching DLL for **Heroes of Might and Magic V: Tribes of the East**, H5X mod build (`H5X.exe`, 32-bit, ToE 3.1 based).
Fork of [dredknight/H5_DLL](https://github.com/dredknight/H5_DLL). `CURSOR.md` is the equivalent guide for Cursor; this file is the Claude Code one.

The mod's content (game data, Lua scripts, UI and encyclopedia, texts) is managed in `G:\__H5__\heroes-expansion`. Refer to its `CLAUDE.md` when needed.

Binary / address conventions (always applies):
@.cursor/rules/h5x-re-binary.mdc

## Build & deploy

```bash
"/c/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/MSBuild.exe" H5_DLL.sln -p:Configuration=Release -p:Platform=x86 -m -v:minimal -nologo
```

- Output: `Release\H5_DLL.dll`. Toolset v145 locally (CI overrides to v143), Win32 only, static CRT, buffer security checks off (`/GS-`).
- **Rebuild after every source change and fix errors until it compiles** (project rule, see `CURSOR.md`).
- Deploy: the game loads it as **`um.dll`** from `G:\__H5__\H5Xdev\bin`. `.sync-dll.ps1` renames + moves it to `%H5_Folder%\bin` — its fallback path is the vanilla Ubisoft install, so set `H5_Folder=G:\__H5__\H5Xdev` (or copy by hand).
- Runtime log: `H5.log` in the game's working dir (`bin\`), truncated on each launch. Every patched value/address is logged.
- CI: `.github/workflows/build.yml` builds on push/PR and uploads `um.dll` as an artifact.

## How the DLL gets control

`H5X.exe` imports `TrackingCount` from `um.dll` (originally Ubisoft's UbiStats telemetry). `src/dllmain.cpp` exports a replacement `TrackingCount` that does not forward to the original; its first call runs `main()` (`src/mainH5.cpp`) once (guard flag `MMH55_LOADED`, later calls are no-ops):

1. `init_patches(doc)` calls every `*_init` in a fixed order; each pushes `assembly_patch` entries into the global `assembly_patches` vector.
2. The apply loop switches on `patch_type` and writes into the live process after `VirtualProtect`.

`DllMain` does nothing. All addresses are **absolute VAs of H5X.exe** — no ASLR handling, no signature scanning.

## Repository layout

| Path | Role |
|---|---|
| `src/dllmain.cpp` | Entry point + `TrackingCount` export |
| `src/mainH5.h` / `.cpp` | `patch_type` enum, `assembly_patch` struct, all `*_init` declarations, `init_patches()` order, apply loop |
| `src/pch.h` | Precompiled header — first include of every `.cpp`; pulls in `mainH5.h`, `globals.h`, `types/{types,Functions,Artifacts,Skills}.h`, `structs/{Hero,Creature}.h` (and `CombatUnit.h` through them). `structs/Spell.h` and `types/Abilities.h` must be included explicitly |
| `src/pugixml.*` | Vendored XML parser (only for the dormant config path) |
| `src/utility_functions.cpp` | `JumpToFunction`, `ConditionalJumpToFunction`, NOP fill, byte/ptr writers, dormant XML/.pak readers |
| `src/globals.*` | Logging, `assignValueToAddress<T>`, shared float/int constants (`constf_0_5`, `consti_2`, …) used as memory operands from asm |
| `src/types/Functions.*` | Typed pointers to game functions (`count_equipped_artifact`, `has_skill`, `engine_alloc`, …) |
| `src/types/types.h` | One typedef per calling convention/signature + vtable slot aliases (`GetInt`, `GetPtr`, `SetATBValue`, …) |
| `src/types/{Artifacts,Skills,Abilities,HeroClasses,HeroSpecs,Spells}.h` | Game ID enums (`ARTIFACT_ID` + `ARTIFACT_SET_ID`, `SKILL_ID`, `CreatureAbility`, `HeroClass`, `HeroSpec`, `SPELL_ID` + `SPELL_SCHOOL_ID` + `SPELL_ELEMENT_ID`); `HeroClasses.h` / `HeroSpecs.h` / `Abilities.h` / `Spells.h` are not in `pch.h`, include them explicitly. Enum names work as inline-asm immediates (`push HERO_SPEC_STORMCALLER`) |
| `src/types/Creatures.h` | `CREATURE_ID` (from the mod's `types.xml`). Not in `pch.h`. A creature family is its base ID compared with `ICreature::base_type_id` |
| `src/structs/*.h` | RE'd vtables/structs, **every vtable the DLL calls** (`X_vtable` with typed slots, `IX` wrapper with methods): `CombatUnit.h` (shared hero/creature combat vtable, `ICombatArmy` combat side), `Hero.h` (AdvMap hero, `ICombatHeroInterface` = NWorld::ICombatHero at +0xA0, favored enemies, join check hero holder), `Creature.h` (army stack `ICreature`, combat stack `ICombatStack` = NWorld::ICombatCreature at +0xA0, `IArmy`), `Combat.h` (`ICombat`, `IArena`, `IRandomGenerator`, unit names), `AdvMap.h` (`IAdventureMap` script owner, `IWorld`, `IPlayer`, `IMapObject`, `IDwelling`), `Script.h` (Lua engine, combat script runner), `Database.h` (XML chunk saver, editor DB / object), `Spell.h`. Not in `pch.h` except `CombatUnit.h` / `Hero.h` / `Creature.h` |
| `src/heroes/<faction>/`, `src/artifacts/` (+ `sets/`), `src/skills/`, `src/abilities/` | **Effect files**: one per hero, artifact, set, skill or ability, plain C++ (see "Effect files"). Compiled by wildcard |
| `src/events/` | The events effect files register on (`Events.h`, registry `Events.cpp`) and the engine hooks that fire them (`CombatHooks.cpp`, `FinishCheckHooks.cpp`, `ScreenHooks.cpp`) and the stat calculations (`Stats.h` and one `*Hooks.cpp` per calculation: attack / defense, morale, luck, speed, health, initiative, spellpower, caster creatures, mana cost, cast ATB, elemental damage and resistance, spell proof, penetration, immunities, attack damage, abilities, starting rage, unit setup) |
| `src/combat/` | What effects do and show in a combat: `CombatActions.h` (actions and queries), `CombatFeedback.h` (visuals, combat log lines) |
| `src/adventure/` | What effects do on the adventure map: `AdventureActions.h` (`MapHero`: primary stats, experience, mana, resources, army, war machines, spells, artifacts, levels, the hero's random generator, saved values) |
| `src/patches/*.cpp` | Feature modules with their own hooks, one per file: fixes, tweaks and the effects not yet moved to effect files |
| `addresses.txt` | Legacy cheat-sheet of patch sites (artifact/skill/spec checks) and stat functions |
| `.cursor/rules/*.mdc` | RE knowledge base (see below) |
| `.cursor/hooks/sync-*.py` | Regenerate rule files from `src/structs/*.h` |
| `h5x-ghidra-mcp/` | Ghidra project `H5X.rep` + MCP bridge (`bridge_mcp_ghidra.py` → `http://127.0.0.1:8080/`) |
| `shader/` | Separate DLL (`d3d9.dll`): scene shader, see "Scene shader" |
| `Dependencies/` | libzippp/zlib/bz2 libs (linked, only used by dormant `getXmlTree`) |
| `tools/h5m/h5m.py` | Adventure map reader (`summary`, `terrain`, `regions` → region PNG + gate list), see `h5x-map-format.mdc` |
| `tools/h5index/h5index.py` | DB object index (`index.bin`) reader / updater (`stats`, `list`, `diff`, `missing`, `update`), see `h5x-re-index-bin.mdc` |
| `tools/vtables/check_vtables.py` | Checks the `*_vtable` structs of `src/structs`: each slot's `// 0xNN` comment and `call_N` placeholder must match its position (a missing placeholder shifts every later slot). Run it after editing a vtable struct |
| `tools/combattest/build_map.py` | Builds `H5X_CombatTest.h5m` (map script `CombatTest.lua` starts a scripted battle at once: army, war machines, neutral enemy stacks per scenario, restarts after each fight), see `tools/combattest/README.md`. Run in game (ballista and treant scenarios) |

## Effect files

A hero, artifact, set, skill or ability effect goes in its own file, not in a patch module. Adding the file is enough (no `mainH5` or project edit):

```cpp
#include "pch.h"
#include "types/Creatures.h"
#include "events/Events.h"
#include "combat/CombatFeedback.h"

// <name (script name). Specialization: its in-game description>

static const TriggerVisual visual = { nullptr, 0, nullptr };     // ask the user which visual a new trigger gets
static const TriggerLog log_line = { "/Text/Game/.../Name.txt", L"{target} dives at once." };

static bool instant_dive(Battle& battle, const HeroSide& own, ICombatUnit* diver) { ... }

HERO(Gabrielle) {      // or ARTIFACT, ARTIFACT_SET, SKILL, ABILITY
    events::on_dive(when::specialization, instant_dive);
}
```

- **Events** (`events/Events.h`): combat start (once, or per side with a hero), turn, turn end, stack death, between actions, Battle Dive, end of combat check, creature setup, equipment change. They run inside the world's combat simulation on every machine (no script gate, no posted commands). Same-moment effects run by `when::` order, attacker first. An effect that needs a new moment gets a new event, with its hook in `src/events` (all patch sites of these events are there).
- **Stat calculations** (`events/Stats.h`): `stats::creature_attack.add(step::percent, fn)`; the handler changes `stat.value`. They are computed for the screens too: a handler only reads the game. `step::` gives the order (percentages before flat changes for attack / defense; the percentages truncate, so their order matters). All calculations are events now (spell ones too: `ManaCost`, `SpellProof`, `ElementalDamage`..., and the yes / no rules `spell_immunity`, `resistance_bypass`, `creature_ability`, `casters_doubled`...). A file that moved whole keeps its own `_init` for the patches without an event (`InfernoSet.cpp`, `DwarvenSet.cpp`, `DungeonSet.cpp`, `AcademySet.cpp`, `SylvanSet.cpp`, `Dragonsbane.cpp`, `ElementsVirtuoso.cpp`). The only value patches left in a `Mod*.cpp` are the magic resistance constants (`ModMagicDisruption.cpp`).
- **Actions** (`combat/CombatActions.h`): free spell cast on a unit or a cell (`0x0097D7B0`, as Vessel of Elrath; it does nothing with a warcry, which has its own executor `0x009BE6C0`, `warcry`; `fire_spell_at` casts without the hero's animation; the damage of spells and abilities is only queued in the combat's `CDeferredDamageReceiver`, both actions then flush it, `ICombat::damage_receiver()->flush()`), nearest free cell (`nearest_free_cell`, `0x00B3FB50`, the add creature command's own search), walk / walk and hit out of turn (`plan_walk` / `plan_charge` + `run_walk`, the command of the script `commandMove`, built by `0x00C540C0`; it refuses a low ATB), shot / melee hit (`0x00A68740`, ranged flag), the hero's own attack (`0x008CFB50`), a spell's mana cost (`spell_cost`, `0x009781E0`: free casts and abilities pay none), a hero's cast animation (added by the cast and ability actions themselves, effect 500 ms into it; a unit's animation is its slot `+0x100`), special ability (`0x00984A00`, aimed at a cell with `ability_fits` / `use_ability_at`: Gating), skip the turn a unit has just got (`skip_turn`: the turn queue is marked as changed, `FUN_00A2DB60`, the ATB lowered and the order computed again, `0x00A2E310`, as the game skips turns; the turn picker only returns a unit at full ATB, so lowering the ATB alone can leave nobody with the control), add / remove a stack (a summoned one appears with the game's gating effect; `add_stack`'s `appear_at` replaces it with a time, hook at `0x004E16F2`, for a stack with its own visual), defend stance (`0x008A65E0`) and the whole Defend order (`CombatUnit` `+0x204`, which also rolls good morale), aimed special ability, upgrade of an army stack for the combat only (`upgrade_for_combat`: the end of combat write-back `0x004DC920` counts the survivors of the new stack for the replaced one, call at `0x004DC9FD`), Guardian Angel effect, `set_atb` / `set_current_mana` on the unit, random picks with the combat's own generator.
- **Visuals and log lines** (`combat/CombatFeedback.h`): each file declares its own `TriggerVisual` / `TriggerLog`; a log line goes ahead of the lines of the action it announces; nothing in a silent combat.
- **State and modifiers**: `PerCombat<T>` is cleared at each combat start. `Tunable<T>` lets a specialization change a skill or set: the skill declares it in its header (`houndmasters_pack`, `shatter_magic_hero_burn`, `dragon_set_call`), the hero file calls `.tune(...)`.
- Identify creatures by `base_type_id` (`types/Creatures.h`), heroes by specialization ID, **plus the class when two heroes share it** (Siege Engineer Wulfstan / Vittorio, Offender Ash / Jenova, Flamboyant-Incendiary Brand / Agrael, Bombardier Nathir / Sheltem, Embalmer-Brewer Kaspar / Zouleika, Feather Mage Rissa / Elleshar), by script name only without one (Maeve, Raelag, Marder, Arniel, Deleb, Boss1).
- **Adventure map** (same files, same `when::` order; runs inside the world simulation on every machine; plan and script inventory in `docs/advmap-port/`):
  - **Primary stats** (`events/Stats.h`): `stats::primary_attack / defense / spellpower / knowledge` are computed on every read by the hero's four getters (vtable slots patched in `PrimaryStatHooks.cpp`). Use them for every "+N stat" bonus: nothing is saved, starting skills work, losing the skill removes the bonus. `skills/PerLevelStat.h` for the every 7 / 6 / 5 levels ones.
  - **Events**: `events::on_new_day` / `on_new_week` (every hero of every player, garrisons included, none in duel mode; day advance call `0x00998406`), `events::on_income` (the daily resources of the heroes: the handler adds to an `Income`, the game pays it and lists it under "Abilities" in the resource tooltip; `income.new_week` for the weekly gifts; hooked on `0x0098EF10`, calls `0x00994C5D` day advance and `0x00998042` map start, which only shows it, so a handler only reads the game; **use it for every resource an effect gives by the day or week**, never `IPlayer::add_resource`), `events::on_level_up` (hero vtable `+0x1D0`), `events::on_skill(skill, ...)` (a skill applied: starting, learnt, ranked up; the four calls of `0x00B54770`, which holds the game's own one time grants; `patches/LearnGrants.cpp` corrects those that didn't match the descriptions). A one time grant of an effect is remembered with `hero.save` (game script variables `h5x:<hero>:<key>`, saved with the game). `events::on_step` (a step of a hero on its way, movement points spent; call at `0x008DA56E`), `stats::movement_type` (flight, hero vtable `+0x108`), `events::on_after_combat` (once for each hero of the combat still on the map, winner first, with both sides' stacks and losses; world vtable `+0x1F8`, the end handler `0x00AF6680` recording the result, after casualties, experience and loot). The computer player's planning fights end and record the same way, so the event fires for them too; the game rolls the world back after each one (army, experience, script variables seen), so an after-combat handler must only change the world: nothing kept in the DLL, nothing queued or shown outside it.
  - **Artifacts and sets**: 'worn' is `has_artifact` / `artifact_set_count`; `MapHero::artifact_count` also counts the backpack. The perks giving an artifact of the faction set or a neutral set (`skills/ArtifactGift.h`) hold copies of the pools of the mod's `artifacts.lua`: change them when a set changes there.
  - A ported script routine is commented out of its table in the mod's `skills-routines-advmap.lua` / `artifacts-routines-advmap.lua`; then rebuild the game's `data\h5x-lua.pak` (the mod's `tools/sync-lua.ps1`, run from `tools` with `H5_Folder=G:\__H5__\H5Xdev`, game closed), else the game still runs the old routine next to the DLL one. `GetHeroStat` in scripts sees the computed stats. The duel mode script sets the variable `h5x:duel` (`duel_mode`). Map scripts' `GetGameVar` / `SetGameVar` names starting with `h5x:` use the world's variables, the DLL's own (`ScriptSharedVars.cpp`; other names stay in the interface's table in single player).
- H5.log lists the files at startup: `Effects: N files registered: ...`.
- `src/artifacts/` needs its exception in `.gitignore` (a stock rule ignores `artifacts/`).

## Patch module anatomy

Naming: `HeroSpec*.cpp` = specializations, `*Fix.cpp` = bug fixes, artifact/skill/spell names otherwise. Each file opens with a comment block describing the gameplay effect.

```cpp
#include "pch.h"

// <gameplay description>

void FooFork();
int Foo_fork   = 0x00B4CA2B;   // patch site (H5X.exe VA)
int Foo_return = 0x00B4CA31;   // resume address

void Foo_init(pugi::xml_document& doc) {
    assembly_patches.push_back({ PATCH_HOOK, Foo_fork, 6, FooFork, 0, 0, 0 });
}

__declspec(naked) void FooFork() {
    __asm {
        // replay the overwritten instructions, new logic, then:
        jmp [Foo_return]
    }
}
```

`assembly_patch` aggregate order: `{ type, address, size, hookedFunction, value_int, value_float, value_double, value_bytes }`.

| `patch_type` | Fields read | Effect |
|---|---|---|
| `PATCH_HOOK` | address, size, hook | NOP `size` bytes, then `E9 rel32` → hook. `size ≥ 5` |
| `PATCH_CALL` | address, size, hook | Same with `E8` |
| `HOOK_JE` / `HOOK_JNE` | address, size, hook | NOP `size`, then `0F 84/85 rel32`. `size ≥ 6` |
| `PATCH_BYTE` | address, value_int | Low byte of `value_int` |
| `PATCH_INT` / `PATCH_FLOAT` | address, value_int / value_float | 4-byte write |
| `PATCH_NOP` | address, size | Fill with `0x90` |
| `PATCH_WRTE` | address, size, value_bytes | Hex string, e.g. `"B801000000C3"`; `size` = byte count |
| `PATCH_FLOAT_PTR` / `PATCH_DOUBLE_PTR` | address, value_float / value_double | Overwrites a pointer operand to point at the value stored **inside the vector element** |
| `PATCH_DOUBLE` | — | **Not implemented** in the apply loop (logs "Unsupported patch type") |

### Adding a patch — checklist

1. Create `src/patches/Foo.cpp` (pattern above). Patch sites come from Ghidra on **H5X.exe**; cross-check bytes being overwritten and choose `size` to end on an instruction boundary.
2. Add `<ClCompile Include="src\patches\Foo.cpp" />` to `H5_DLL.vcxproj` (and `H5_DLL.vcxproj.filters`) — files not listed there are silently not compiled.
3. Declare `void Foo_init(pugi::xml_document& doc);` in `src/mainH5.h` (grouped by category).
4. Call it in `init_patches()` in `src/mainH5.cpp`, in the matching group, with the `// OK` marker once tested in game.
5. Build. Then test in game and check `H5.log`.

Before hooking an address, grep `src/patches` for it (and nearby addresses) — several modules patch the same functions (e.g. the stat functions listed in `addresses.txt`), and two hooks on overlapping bytes break each other silently.

### Inline asm idioms used throughout

- **Game calls**: `call [count_equipped_artifact]` — call through the global function pointer. `__thiscall` ⇒ `this` in `ecx`, args pushed right-to-left, callee cleans.
- **Vtable calls**: every vtable the DLL calls, from C++ or asm, is defined in `src/structs` as `X_vtable` (typed slots, `int* call_N` placeholders, `// 0xNN (dec) - impl VA, meaning` comments) with an `IX` wrapper whose methods call `instance->slot((int*)this, ...)`; add the class or slot there first, never index a vtable by a raw offset. C++: `hero->inventory()`, `((ICombat*)combat)->is_silent()`. Asm: `mov edx,[ecx]` / `call dword ptr [edx]Hero_vtable.get_skill_mastery` (MSVC needs the `[reg]Type.member` form; `[reg + Type.member]` doesn't compile). Then run `tools/vtables/check_vtables.py`.
- **Virtual-base adjust** (reach the hero interface from a combat subobject):
  `mov eax,[edi+4]` / `mov ecx,[eax+8]` / `mov edx,[ecx+edi+4]` / `lea ecx,[ecx+edi+4]` / `call [edx]CombatUnit_vtable.has_skill` or `.has_hero_spec`.
- **Side → hero chain**: unit `CombatUnit_vtable.get_side` (own) / `.get_enemy_side` → `CombatArmy_vtable.get_combat_hero` (ICombatHeroInterface) → `CombatHeroInterface_vtable.get_hero` (IHero) → `Hero_vtable.get_inventory`. C++: `combat_creature_detail::side_combat_hero(unit->side())`, `combat_hero_from_outer` for its CombatUnit.
- **Combat subobjects**: from the CombatUnit subobject `this` (vtable at `+0x11C` hero / `+0x148` creature in the complete object), the object's vbptr is at `this-0x118` / `this-0x144` — hence `mov eax,[esi-0x144]; mov ecx,[eax+8]` in creature hooks. `0x68` / `0x94` are the usual vtable-thunk adjustments (`sub ecx,[ecx-4]; sub ecx,0x94`). Constants: `Combat*_subobject_offset` / `Combat*_vbptr_offset` in `CombatUnit.h`.
- **Constants**: use `globals.h` `constf_*` as memory operands (`fmul [constf_0_5]`) instead of new magic floats; add new ones there if missing.
- **Return**: `jmp [X_return]` where `X_return` is a global `int` holding the VA. Hooks may have several exits — e.g. `LuckHooks.cpp` jumps to `LuckRoll_return` (normal path) or `LuckRoll_end` (skip the original logic).
- **C++ helpers from asm**: put non-trivial logic in a normal C++ function declared `__fastcall` (args in `ecx`/`edx`) or `__stdcall`, and `call` it from the naked hook. Helpers shared between modules get a header next to the patch (e.g. `skills/ElementPower.h`, shared by the four element power perks). Typed wrappers `ICombatUnit` (`structs/CombatUnit.h`) / `ICombatHero` (`structs/Hero.h`) give C++ access to vtable slots. Preferred shape: the naked stub only passes registers to the helper, applies its result and replays the overwritten instructions (e.g. `events/ManaCostHooks.cpp`, `ColdDeathFix.cpp`); side heroes through `owner_hero` / `enemy_hero` / `side_hero_unit` (`types/Functions.h`). Check what the code at the return address reads: the helper clobbers `eax` / `ecx` / `edx` and the flags.
- **Float math in helpers**: a single float `*` / `+` gives the same result in C++ as the x87 code; a chain of x87 operations rounded at the end (`fild` / `fmul` / `fistp`, `fmul` then `fsubr`) can round differently from SSE C++ code depending on the game's FPU precision, so keep such chains as inline x87 inside the helper (`ninety_percent` in `skills/ElementPower.h`, `one_minus_percent` in `HeroSpecOverheater.cpp`).
- Naked functions have no prologue: preserve every register/flag the original code still needs after the return address, and replicate the instructions the jump overwrote.

## Scene shader

`shader/H5X_Shader.vcxproj` (in the solution) builds `Release\shader\d3d9.dll`, a Direct3D 9 proxy independent from `um.dll`. **Read `shader/CLAUDE.md` before any work on it.** It hooks `0x0066CA80` and `0x0066CFE0`: don't patch these two addresses in `um.dll`.

## Reverse-engineering knowledge

- **Ghidra is authoritative**: project `h5x-ghidra-mcp/H5X.rep`, loaded from `G:\__H5__\H5Xdev\bin\H5X.exe`. `H5_Game.exe` in the same folder is the vanilla exe — its addresses do **not** match.
- Ghidra MCP (`mcp__ghidra__*` tools, configured in `.mcp.json` for Claude Code and `.cursor/mcp.json` for Cursor): decompile/disassemble by address, xrefs, rename, comments. Needs Ghidra running with the GhidraMCP plugin on port 8080; MCP servers load at session start. Raw bytes (vtables, thunks, constants) can be read from `H5X.exe` directly with the section table above.
- Naming: functions named by the project use the `func_*` prefix.
- The rules' section table lists **RVAs** (add `0x400000` for VAs). `.text` file offset = `VA − 0x400C00`.
- Rule files (Cursor auto-loads them; in Claude Code read the relevant one on demand):
  - `.cursor/rules/h5x-re-combat-unit.mdc` — full 181-slot `CombatUnit` vtable (hero `0x00E8499C`, creature `0x00E4FBA4`), impls after thunks with Ghidra names. **Auto-generated** from `src/structs/CombatUnit.h`.
  - `.cursor/rules/h5x-re-combat-atb.mdc` — ATB slots, `func_SetUnitATB` behaviour (caps at 1.25, no lower clamp), `lua_setATB` command flow, arena vtable, combat Lua function table (don't overwrite its terminator), engine → Lua callbacks (`DoPrepare`, `UnitMove`, `UnitDeath`, H5X `UnitAttack`).
  - `.cursor/rules/h5x-re-spell-casting.mdc` — `func_CastSpell` @ `0x0097D7B0`: spell-ID dispatch table, named callees, event sizes, post-cast ATB.
  - `.cursor/rules/h5x-re-artifact-sets.mdc` — hero set piece counts (`IHero` +0x328) and class (+0x258), set ID list with exe call sites, the 10 → 40 set expansion, Haven set hooks.
  - `.cursor/rules/h5x-re-save-format.mdc` — `.sav` layout and saver encoding (varints, tagged fields, object chunks, object table), save/load entry points, single-player interface stack roots, window and screen fields as saved (`DocWindowSaveFix`).
  - `.cursor/rules/h5x-map-format.mdc` — `.h5m` maps: archive layout, `map.xdb` objects / players / footprints, `GroundTerrain.bin` encoding, coordinates (y up, counter-clockwise rotation), H5X_Stadium layout.
  - `.cursor/rules/h5x-re-index-bin.mdc` — `index.bin` (DB objects by class `TypeID`): layout, type IDs from `types.xml`, listing rule, exe loader and per-VFS merge, updating it with the mod's content.
  - `.cursor/rules/h5x-re-neutral-heroes.mdc` — design notes for hero-led neutral stacks (not implemented): why map heroes need an owner, monster fight setup and its defender hero slot (guarded loader `0x00856460`), Lua `StartCombat` ambush, prison heroes as the editor-side hero configuration, open questions.
  - `.cursor/rules/h5x-re-lua-engine.mdc` — Lua 4.0 script engine: contexts (`combat`, `advmap`, `town`, `tutorial`) and their function tables, `CLuaScriptEngine`, C function conventions and argument format, core functions (`sleep`, `startThread`, `doFile`, …), engine → Lua calls (waited `Callback`, triggers), single player vs multiplayer gates, H5X Lua extensions. Script-side API: `heroes-expansion/.cursor/rules/lua.md`.
  - `.cursor/rules/h5x-re-rmg.mdc` — random map generator: pipeline steps and per-zone placers (`func_RMG_*`, `func_RMGZone_*`), template / parameter data, RMG random generator, treasure blocks (the only RMG artifacts: pool from `Artifacts.xdb`, value window, placement that fails silently), guard strength by monster level, the three MMH55 RMG exe patches not yet ported.
- Struct headers are the source of truth for vtables; after editing `CombatUnit.h`, `Hero.h` or `Creature.h`, regenerate the rules (Cursor does this via `afterFileEdit`; Claude Code does not):
  ```bash
  python .cursor/hooks/sync-combat-unit-rule.py
  ```
  (likewise `sync-hero-rule.py` → `h5x-re-hero-stats.mdc`, `sync-creature-rule.py` → `h5x-re-combat-creature.mdc`; those two outputs are not currently committed.)
- `addresses.txt` is older and partly vanilla-derived — verify any address from it in Ghidra before use.

## Current state

- All values are hardcoded. The `pugi::xml_document& doc` passed to every `*_init` is empty; `get*ValueFromXdb` / `getXmlTree` exist but are unused.
- What a patch does, and why, is in the header comment of its file. What is tested in game: the `// OK` markers in `init_patches()` and, for effects, `docs/testing-status.md`.
- Switched off in `init_patches()`: `RmgTeams_init` (teams still missing in game, to resume later), `ConjureAtb_init`, and the temporary diagnostics `DiagnosticsMP_init`, `RmgArtifactLog_init`, `RmgGuardLog_init`.
- Never called: `ArtfsetRepoint_init` (`ArtfsetExpand.cpp`), `CreatureCount_init` (`CreatureCount.cpp` is not in `H5_DLL.vcxproj` either).
- The Shackles of the Last Man icon needs the mod's spell count exe patch (`h5m_spells-count.yml`); it is skipped without it.
- MinHook is referenced via NuGet (`packages.config`) but unused.

## Infrastructure quirks to know

- `JumpToFunction` / `ConditionalJumpToFunction` restore the page protection over `sizeof(len)` (4 bytes), not `len` — harmless in practice but don't rely on protection being restored.
- `ConditionalJumpToFunction` logs with `ERROR` (the Windows macro, `0`) instead of `ERRROR`; if `VirtualProtect` ever fails there, `writeLog` receives a null string.
- `*_PTR` patches make game code point into `assembly_patches` storage: never push to that vector after the apply loop has run.
- Logging writes per patch (`assignValueToAddress` logs every value) — the log is verbose by design; `logs_enabled` in `globals.cpp` toggles it.
