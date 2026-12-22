#include "pch.h"
#include "CombatCommands.h"
#include "LuaScript.h"
#include <algorithm>
#include <string>
#include <vector>

// Helpers of the native combat routines (CombatCommands.h).
// Its patch runs the queued visuals (flying signs, animations, spell effects) from the arena screen update FUN_0054AD10, after the
// loop over the new combat events, once the screen is idle again: the same test as the screen's own before it goes on
// (0x0054B478). The events carry no timing for this (their visuals list is empty, +0x438 stays 0).

// Summon columns: the offset from the hero's end of the battlefield (the Lua SummonCreatureSideOffset)
static const int first_column = 2;
static const int last_column = 15;
static const int WAR_MACHINE_BALLISTA = 1;

static const int manager_combat = 0x2A0;      // CCombat
static const int manager_clock = 0x2B4;       // arena clock and camera sequence object (0x00559C30, 0x00559CC0)
static const int manager_state = 0x2E0;       // screen state flags: 0x80 waiting for input, 0x10 playing an action
static const int manager_has_script = 0x4F0;  // byte: this machine loaded the combat script
static const int manager_arena = 0x57C;       // NCombatArenaScript::ICombatArenaCommon subobject (vtable Arena_vtable_addr)

// Combat commands of 0x14 bytes {vtable, refcount x2, unit, value}: constructor(this, unit**, value*)
typedef void(__thiscall* UnitValueCommandCtorFn)(int*, ICombatUnit**, void*);
static const UnitValueCommandCtorFn set_atb_command_ctor = (UnitValueCommandCtorFn)0x00566800;    // CSetATBValue
static const UnitValueCommandCtorFn set_mana_command_ctor = (UnitValueCommandCtorFn)0x0054EA30;   // CSetCombatCasterMana
// CEnableCombatFinishChecksCmd has the same shape, with the combat in place of the unit

// NWorld add stack command (vtable 0x00E17FF8, 0x30 bytes), posted by lua_SummonCreature / lua_AddCreature:
// (army**, type*, count*, {x, y}*, name string*, flag* (their optional boolean), summoned*)
typedef void(__thiscall* AddCreatureCommandCtorFn)(int*, ICombatArmy**, int*, int*, int*, void*, bool*, bool*);
static const AddCreatureCommandCtorFn add_creature_command_ctor = (AddCreatureCommandCtorFn)0x0056F690;
// NWorld remove unit command (vtable 0x00E17B74, 0x10 bytes), posted by lua_removeUnit
typedef void(__thiscall* RemoveUnitCommandCtorFn)(int*, ICombatUnit**);
static const RemoveUnitCommandCtorFn remove_unit_command_ctor = (RemoveUnitCommandCtorFn)0x004DD780;

// Engine strings {begin, end, capacity end}
struct EngineString { char* begin; char* end; char* capacity; };
struct EngineWString { wchar_t* begin; wchar_t* end; wchar_t* capacity; };
typedef void(__thiscall* StringCtorFn)(EngineString*, const char*);
static const StringCtorFn engine_string_ctor = (StringCtorFn)0x00401AB0;
// ecx = path of a text file: its content, kept by the engine (empty when the file is missing)
typedef EngineWString*(__thiscall* LoadTextFn)(EngineString*);
static const LoadTextFn load_text = (LoadTextFn)0x004C7430;
typedef void*(__cdecl* DynamicCastFn)(void*, long, int, int, int);
static const DynamicCastFn dynamic_cast_object = (DynamicCastFn)0x00D119FC;   // __RTDynamicCast
static const int RTTI_COMBAT_ARENA_VIEW = 0x00F32258;                         // NCombatArenaScript::ICombatArena

static const double sign_duration = 9.0;   // seconds, as the signs of the mod's Lua scripts
static const double sign_stagger = 2.0;    // seconds between two different signs over one unit

typedef void(__thiscall* AnimationCommandCtorFn)(int*, ICombatUnit**, int*, EngineString*, bool*);
static const AnimationCommandCtorFn animation_command_ctor = (AnimationCommandCtorFn)0x0056F630;   // 0x24 bytes
static const int animation_one_shot = 3;   // the Lua ONESHOT

// ecx = spell ID, edx = index in the spell's <visuals>: the SpellVisual object, null when the spell has none
typedef int*(__fastcall* SpellVisualFn)(int, int);
static const SpellVisualFn spell_visual = (SpellVisualFn)0x00A35430;
// ecx = name: the SpellVisual of this combat effect in the RPG root (the good morale effect plays "GOOD_MORALE" this
// way), null when unknown
typedef int*(__fastcall* NamedVisualFn)(EngineString*);
static const NamedVisualFn named_visual = (NamedVisualFn)0x00BCB5D0;
// ecx = name: the text of this entry of the UI root (UIGameRoot), kept by the engine. LOG_PLAYER_SELF and
// LOG_PLAYER_ENEMY are the colour tags of the combat log lines.
typedef EngineWString*(__fastcall* RootTextFn)(EngineString*);
static const RootTextFn root_text = (RootTextFn)0x007C3F50;

// The combat log of the arena screen (NUI::CCombatEventList, at manager +0x448) keeps its pending lines sorted by time
// and shows each one once the combat clock reaches it (0x0055A870). Its own lines are added this way by 0x0055A710.
struct LogEntry { unsigned time; EngineWString text; };
struct LogEntries { LogEntry* begin; LogEntry* end; LogEntry* capacity; };
static const int manager_log_entries = 0x464;    // the pending lines
static const int manager_local_player = 0x2A4;   // IPlayer* of this screen, may be null
// thiscall(vector, position, entry*): inserts a copy
typedef LogEntry*(__thiscall* InsertLogEntryFn)(LogEntries*, LogEntry*, const LogEntry*);
static const InsertLogEntryFn insert_log_entry = (InsertLogEntryFn)0x0055B030;

typedef unsigned(__thiscall* ArenaTimeFn)(int*);
static const ArenaTimeFn arena_time = (ArenaTimeFn)0x00559C30;   // milliseconds

// Screen state flags in which an action is still playing
static const unsigned screen_busy_states = 0x1E57;
typedef bool(__thiscall* CameraBusyFn)(int*);
static const CameraBusyFn camera_busy = (CameraBusyFn)0x00559CC0;

// A queued visual older than this belongs to a combat that ended before the queue ran
static const unsigned visual_lifetime = 30000;

struct CombatVisual {
	int* combat;
	unsigned queued_at;
	ICombatUnit* unit;
	std::string text;        // flying sign: its text file
	std::string animation;   // animation: its name
	int spell;               // effect: the spell whose visual is played
	std::string effect;      // effect: its name
	std::wstring line;       // combat log line
};
static std::vector<CombatVisual> pending_visuals;

// A created stack waiting for its ATB (set_atb_when_present)
struct PendingUnit {
	int* combat;
	unsigned queued_at;
	std::string name;
	float atb;
	int count;
	const TriggerVisual* arrival;
};
static std::vector<PendingUnit> pending_units;

// A visual waiting for a new stack (show_on_new_stack)
struct PendingArrival {
	int* combat;
	unsigned queued_at;
	ICombatArmy* side;
	int type;
	std::vector<ICombatUnit*> existing;   // the side's units before the stack was created
	const TriggerVisual* visual;
	const TriggerLog* log;
	ICombatUnit* source;
};
static std::vector<PendingArrival> pending_arrivals;

static int summon_count;   // for the script names of add_stack

static void queue_visual(IArena* arena, CombatVisual visual) {
	char* manager = (char*)arena - manager_arena;
	visual.combat = *(int**)(manager + manager_combat);
	visual.queued_at = arena_time(*(int**)(manager + manager_clock));
	// Several deaths at once queue the same visual again: once is enough. Log lines are all kept.
	for (const CombatVisual& queued : pending_visuals) {
		if (visual.line.empty() && queued.line.empty() && queued.unit == visual.unit && queued.spell == visual.spell
			&& queued.text == visual.text && queued.animation == visual.animation && queued.effect == visual.effect) return;
	}
	pending_visuals.push_back(visual);
}

void queue_flying_sign(IArena* arena, ICombatUnit* unit, const char* path) {
	queue_visual(arena, { nullptr, 0, unit, path, std::string(), 0 });
}

void queue_animation(IArena* arena, ICombatUnit* unit, const char* name) {
	queue_visual(arena, { nullptr, 0, unit, std::string(), name, 0 });
}

void queue_spell_effect(IArena* arena, ICombatUnit* unit, int spell_id) {
	queue_visual(arena, { nullptr, 0, unit, std::string(), std::string(), spell_id });
}

void queue_trigger_visual(IArena* arena, ICombatUnit* unit, const TriggerVisual& visual) {
	if (visual.sign) queue_flying_sign(arena, unit, visual.sign);
	if (visual.spell) queue_spell_effect(arena, unit, visual.spell);
	if (visual.animation) queue_animation(arena, unit, visual.animation);
	if (visual.effect) queue_visual(arena, { nullptr, 0, unit, std::string(), std::string(), 0, visual.effect });
}

static std::wstring file_text(const char* path) {
	EngineString file;
	engine_string_ctor(&file, path);
	EngineWString* content = load_text(&file);
	engine_free(file.begin);
	if (!content || content->begin == content->end) {
		writeLog(ERRROR, "CombatRoutines: no text " + std::string(path));
		return std::wstring();
	}
	return std::wstring(content->begin, content->end);
}

static std::wstring display_name(ICombatUnit* unit) {
	if (!unit) return std::wstring();
	EngineWString name = { nullptr, nullptr, nullptr };
	unit->name_wstring(&name);
	if (!name.begin) return std::wstring();
	std::wstring result(name.begin, name.end);
	engine_free(name.begin);
	return result;
}

static void replace_key(std::wstring& text, const std::wstring& key, const std::wstring& value) {
	for (size_t at = text.find(key); at != std::wstring::npos; at = text.find(key, at + value.size())) {
		text.replace(at, key.size(), value);
	}
}

// Empty when there is no combat or source
static std::wstring log_line(IArena* arena, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target, int value) {
	char* manager = (char*)arena - manager_arena;
	ICombat* combat = arena->combat();
	if (!combat || !source) return std::wstring();

	std::wstring text = log.text;
	replace_key(text, L"{source}", display_name(source));
	replace_key(text, L"{target}", display_name(target));
	replace_key(text, L"{value}", std::to_wstring(value));

	// The colour the game gives its lines: this screen's player or the enemy (no screen player: the attacker's)
	IPlayer* local = *(IPlayer**)(manager + manager_local_player);
	if (!local && combat->army(0)) local = combat->army(0)->owner();
	const char* colour_name = source->side()->owner() == local ? "LOG_PLAYER_SELF" : "LOG_PLAYER_ENEMY";
	EngineString key;
	engine_string_ctor(&key, colour_name);
	EngineWString* colour = root_text(&key);
	engine_free(key.begin);

	std::wstring line = colour && colour->begin ? std::wstring(colour->begin, colour->end) : std::wstring();
	line += file_text(log.name) + L":<body_bright> " + text;
	return line;
}

void queue_log_line(IArena* arena, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target, int value) {
	std::wstring line = log_line(arena, log, source, target, value);
	if (!line.empty()) queue_visual(arena, { nullptr, 0, nullptr, std::string(), std::string(), 0, std::string(), line });
}

// Inserted after the lines of the same time or earlier, as the game does: it shows at the next screen update
static void add_log_line(char* manager, ICombat* combat, std::wstring line) {
	LogEntries* entries = (LogEntries*)(manager + manager_log_entries);
	unsigned now = combat->clock()->now();
	LogEntry* position = entries->begin;
	while (position != entries->end && position->time <= now) position++;
	wchar_t* end = &line[0] + line.size();
	LogEntry entry = { now, { &line[0], end, end } };
	insert_log_entry(entries, position, &entry);
}

void write_log_line(IArena* arena, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target, int value) {
	std::wstring line = log_line(arena, log, source, target, value);
	if (!line.empty()) add_log_line((char*)arena - manager_arena, arena->combat(), line);
}

static void show_flying_sign(IArena* arena, ICombatUnit* unit, const char* path, double delay) {
	EngineString file;
	engine_string_ctor(&file, path);
	EngineWString* content = load_text(&file);
	engine_free(file.begin);
	if (!content || content->begin == content->end) {
		writeLog(ERRROR, "CombatRoutines: no text " + std::string(path));
		return;
	}
	std::wstring text(content->begin, content->end);

	IArenaView* view = (IArenaView*)dynamic_cast_object(arena, 0, RTTI_COMBAT_ARENA, RTTI_COMBAT_ARENA_VIEW, 0);
	if (!view) return;
	wchar_t* end = &text[0] + text.size();
	EngineWString sign = { &text[0], end, end };
	view->show_flying_sign((int*)&sign, unit->position_ptr(), delay, sign_duration);
}

static void post_animation(IArena* arena, ICombatUnit* unit, const char* name) {
	int* command = (int*)engine_alloc(0x24);
	if (!command) return;
	EngineString animation;
	engine_string_ctor(&animation, name);
	int action = animation_one_shot;
	bool flag = true;                       // as lua_playAnimation
	animation_command_ctor(command, &unit, &action, &animation, &flag);
	engine_free(animation.begin);
	arena->post_command(command);
}

static void play_visual(ICombatUnit* unit, int* visual) {
	ICombat* combat = (ICombat*)unit->combat();
	if (!combat || !visual) return;
	unit->play_effect(combat->clock()->now(), visual);
}

// Every screen update, whatever the screen is doing
static void run_pending_units(char* manager) {
	if (pending_units.empty()) return;
	IArena* arena = combat_arena((int*)manager);
	if (!arena) return;
	unsigned now = arena_time(*(int**)(manager + manager_clock));
	int* combat = *(int**)(manager + manager_combat);
	for (size_t i = 0; i < pending_units.size();) {
		PendingUnit pending = pending_units[i];
		if (pending.combat != combat || now - pending.queued_at > visual_lifetime) {
			pending_units.erase(pending_units.begin() + i);
			continue;
		}
		const char* begin = pending.name.c_str();
		EngineString name = { (char*)begin, (char*)begin + pending.name.size(), (char*)begin + pending.name.size() };
		ICombatUnit* unit = (ICombatUnit*)arena->find_unit((const char**)&name);
		if (!unit || engine_object_released((int*)unit) || unit->is_dead()
			|| (pending.count && unit->count() != pending.count)) {
			i++;
			continue;
		}
		pending_units.erase(pending_units.begin() + i);
		post_set_atb(arena, unit, pending.atb);
		if (pending.arrival) queue_trigger_visual(arena, unit, *pending.arrival);
	}
}

static void run_pending_arrivals(char* manager) {
	if (pending_arrivals.empty()) return;
	IArena* arena = combat_arena((int*)manager);
	if (!arena) return;
	unsigned now = arena_time(*(int**)(manager + manager_clock));
	int* combat = *(int**)(manager + manager_combat);
	for (size_t i = 0; i < pending_arrivals.size();) {
		const PendingArrival& pending = pending_arrivals[i];
		if (pending.combat != combat || now - pending.queued_at > visual_lifetime) {
			pending_arrivals.erase(pending_arrivals.begin() + i);
			continue;
		}
		ICombatUnit* arrived = nullptr;
		SideUnits units(pending.side);
		for (int u = 0; u < units.size() && !arrived; u++) {
			ICombatUnit* unit = units[u];
			if (!unit || !is_creature(unit) || unit->is_dead()) continue;
			if (((ICombatStack*)unit->combat_stack())->creature()->type_id != pending.type) continue;
			if (std::find(pending.existing.begin(), pending.existing.end(), unit) == pending.existing.end()) arrived = unit;
		}
		if (!arrived) {
			i++;
			continue;
		}
		PendingArrival done = pending;
		pending_arrivals.erase(pending_arrivals.begin() + i);
		// two stacks of one creature awaited at once: this one is taken
		for (PendingArrival& other : pending_arrivals) {
			if (other.side == done.side && other.type == done.type) other.existing.push_back(arrived);
		}
		if (done.visual) queue_trigger_visual(arena, arrived, *done.visual);
		if (done.log) queue_log_line(arena, *done.log, done.source, arrived, arrived->count());
	}
}

static bool combat_screen_idle(int* manager) {
	char* base = (char*)manager;
	return !(*(unsigned*)(base + manager_state) & screen_busy_states) && !camera_busy(*(int**)(base + manager_clock));
}

static unsigned combat_screen_time(int* manager) {
	return arena_time(*(int**)((char*)manager + manager_clock));
}

static void run_visuals(char* manager) {
	if (pending_visuals.empty()) return;
	if (!combat_screen_idle((int*)manager)) return;
	unsigned now = arena_time(*(int**)(manager + manager_clock));

	std::vector<CombatVisual> visuals;
	visuals.swap(pending_visuals);
	int* combat = *(int**)(manager + manager_combat);
	IArena* arena = combat_arena((int*)manager);
	if (!arena) return;
	for (const CombatVisual& visual : visuals) {
		if (visual.combat != combat || now - visual.queued_at > visual_lifetime) continue;
		if (!visual.line.empty()) {
			ICombat* current = arena->combat();
			if (current) add_log_line(manager, current, visual.line);
			continue;
		}
		if (engine_object_released((int*)visual.unit)) continue;
		if (visual.spell) play_visual(visual.unit, spell_visual(visual.spell, 0));
		else if (!visual.effect.empty()) {
			const char* begin = visual.effect.c_str();
			char* end = (char*)begin + visual.effect.size();
			EngineString name = { (char*)begin, end, end };
			play_visual(visual.unit, named_visual(&name));
		}
		else if (visual.text.empty()) post_animation(arena, visual.unit, visual.animation.c_str());
		else {
			double delay = 0.0;
			for (const CombatVisual* earlier = visuals.data(); earlier != &visual; earlier++) {
				if (!earlier->text.empty() && earlier->unit == visual.unit) delay += sign_stagger;
			}
			show_flying_sign(arena, visual.unit, visual.text.c_str(), delay);
		}
	}
}

static void __fastcall screen_update(char* manager) {
	run_pending_units(manager);
	run_pending_arrivals(manager);
	run_visuals(manager);
}

void VisualsFlushFork();
int VisualsFlush_fork = 0x0054B43E;     // FUN_0054AD10, after the event loop: mov edi,[esp+44h] / mov edx,[esp+48h]
int VisualsFlush_return = 0x0054B446;

void CombatCommands_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, VisualsFlush_fork, 8, VisualsFlushFork, 0, 0, 0 });
}

// esi = FUN_0054AD10's this, the manager is at esi - 0x564
__declspec(naked) void VisualsFlushFork() {
	__asm
	{
		pushad
		lea ecx, [esi - 0x564]
		call screen_update
		popad
		mov edi, dword ptr [esp + 0x44]
		mov edx, dword ptr [esp + 0x48]
		jmp [VisualsFlush_return]
	}
}

IArena* combat_arena(int* manager) {
	IArena* arena = (IArena*)((char*)manager + manager_arena);
	if (*(int*)arena != Arena_vtable_addr) {
		writeLog(ERRROR, "CombatRoutines: no combat arena at the manager +0x57C");
		return nullptr;
	}
	return arena;
}

bool combat_has_script(int* manager) {
	return manager && *((char*)manager + manager_has_script);
}

static void post_unit_value(IArena* arena, UnitValueCommandCtorFn ctor, ICombatUnit* unit, void* value) {
	int* command = (int*)engine_alloc(0x14);
	if (!command) return;
	ctor(command, &unit, value);
	arena->post_command(command);
}

void post_set_atb(IArena* arena, ICombatUnit* unit, float value) {
	post_unit_value(arena, set_atb_command_ctor, unit, &value);
}

void set_mana(IArena* arena, ICombatUnit* unit, int value) {
	unit->set_current_mana(value);
	post_unit_value(arena, set_mana_command_ctor, unit, &value);
}

void post_add_creature(IArena* arena, ICombatArmy* side, int type, int count, int x, int y, const std::string& name,
	bool summoned) {
	int* command = (int*)engine_alloc(0x30);
	if (!command) return;
	const char* begin = name.c_str();
	EngineString script_name = { (char*)begin, (char*)begin + name.size(), (char*)begin + name.size() };
	int position[2] = { x, y };
	bool flag = summoned;                   // the Lua passes 1 to SummonCreature and nil (false) to AddCreature
	add_creature_command_ctor(command, &side, &type, &count, position, &script_name, &flag, &summoned);
	arena->post_command(command);
}

std::string add_stack(IArena* arena, ICombatArmy* army, int side, int type, int amount, int offset, bool summoned) {
	std::string name = "side-" + std::to_string(side) + "_creature-" + std::to_string(type) + "_dll"
		+ std::to_string(++summon_count);
	int x = side == 0 ? first_column + offset : last_column - offset;
	writeLog(INFO, "CombatRoutines: " + std::string(summoned ? "summon " : "add ") + std::to_string(amount)
		+ " of creature " + std::to_string(type) + " for side " + std::to_string(side));
	post_add_creature(arena, army, type, amount, x, -1, name, summoned);
	return name;
}

void post_remove_unit(IArena* arena, ICombatUnit* unit) {
	int* command = (int*)engine_alloc(0x10);
	if (!command) return;
	remove_unit_command_ctor(command, &unit);
	arena->post_command(command);
}

void set_atb_when_present(IArena* arena, const std::string& name, float atb, int count, const TriggerVisual* arrival) {
	char* manager = (char*)arena - manager_arena;
	pending_units.push_back({ *(int**)(manager + manager_combat), arena_time(*(int**)(manager + manager_clock)),
		name, atb, count, arrival });
}

void watch_new_stack(IArena* arena, ICombatArmy* side, int type, const TriggerVisual* visual, const TriggerLog* log,
	ICombatUnit* source) {
	char* manager = (char*)arena - manager_arena;
	PendingArrival pending = { *(int**)(manager + manager_combat), arena_time(*(int**)(manager + manager_clock)),
		side, type, {}, visual, log, source };
	SideUnits units(side);
	for (int i = 0; i < units.size(); i++) pending.existing.push_back(units[i]);
	pending_arrivals.push_back(pending);
}

static int CombatCast_func = 0x00566940;   // thiscall(ecx caster, eax target unit or 0; arena, spell, cell*), ret 0Ch

bool cast_spell_command(int* caster, int* target, int* arena, int spell, int* cell) {
	char result;
	__asm
	{
		push cell
		push spell
		push arena
		mov eax, target
		mov ecx, caster
		call [CombatCast_func]
		mov result, al
	}
	return result != 0;
}

bool post_unit_cast(IArena* arena, ICombatUnit* caster, int spell, ICombatUnit* target) {
	int cell[4] = { 0 };
	target->position(cell);
	return cast_spell_command((int*)caster, (int*)target, (int*)arena, spell, cell);
}

bool post_forced_attack(IArena* arena, ICombatUnit* attacker, ICombatUnit* target) {
	if (!arena->can_move((int*)attacker) || !arena->can_reach_attack((int*)attacker, (int*)target)) return false;
	return arena->post_move_attack((int*)attacker, (int*)target);
}

std::string unit_name(ICombat* combat, ICombatUnit* unit) {
	ICombatUnitNames* names = combat->unit_names();
	char** name = names ? names->name((int*)unit) : nullptr;
	return name && name[0] ? std::string(name[0], name[1]) : std::string();
}

typedef int*(__thiscall* GetDataFn)(int*);

int war_machine_type(ICombatUnit* unit) {
	int* machine = unit->war_machine();
	if (!machine || engine_object_released(machine)) return 0;
	int* data = ((GetDataFn)(*(int**)machine)[0])(machine);
	return data ? data[0x1C / 4] : 0;
}

bool is_creature(ICombatUnit* unit) {
	return unit->combat_stack() && !war_machine_type(unit);
}

ICombatUnit* side_ballista(ICombatArmy* side) {
	SideUnits units(side);
	for (int i = 0; i < units.size(); i++) {
		ICombatUnit* unit = units[i];
		if (unit && war_machine_type(unit) == WAR_MACHINE_BALLISTA) return unit;
	}
	return nullptr;
}

bool is_hero_named(IHero* hero, const char* name) {
	const char** script_name = hero->script_name();
	return script_name && script_name[0] && std::string(script_name[0], script_name[1]) == name;
}

typedef void(__thiscall* ArmyUnitsFn)(ICombatArmy*, int*);

SideUnits::SideUnits(ICombatArmy* side) : list{ 0, 0, 0 } {
	if (side) ((ArmyUnitsFn)(*(int**)side)[0x64 / 4])(side, list);
}

SideUnits::~SideUnits() {
	if (list[0]) engine_free((void*)list[0]);
}

ICombatUnit* SideUnits::operator[](int index) const {
	char* object = ((char**)list[0])[index];
	if (!object || !*(int*)(object + 4)) return nullptr;
	return (ICombatUnit*)(object + 4 + *(int*)(*(int*)(object + 4) + 8));
}
