#include "pch.h"
#include "combat/CombatFeedback.h"
#include "patches/LuaScript.h"
#include <vector>

// Visuals and combat log lines of the combat effects (CombatFeedback.h).
// The effects run inside the combat simulation, which has no screen: the flying signs and the log lines are queued, and
// the patch adds them from the arena screen update FUN_0054AD10, after the loop over the new combat events. A sign also
// waits for the screen to be idle again, the same test as the screen's own before it goes on (0x0054B478).

static const int manager_clock = 0x2B4;       // arena clock and camera sequence object (0x00559C30, 0x00559CC0)
static const int manager_state = 0x2E0;       // screen state flags: 0x80 waiting for input, 0x10 playing an action
static const int manager_arena = 0x57C;       // NCombatArenaScript::ICombatArenaCommon subobject (vtable Arena_vtable_addr)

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

// Something queued longer ago belongs to a combat that ended before the queue ran (milliseconds)
static const unsigned queue_lifetime = 60000;

struct PendingSign {
	ICombat* combat;
	unsigned queued_at;
	ICombatUnit* unit;
	const char* path;
};
static std::vector<PendingSign> pending_signs;

struct PendingLine {
	ICombat* combat;
	unsigned queued_at;
	int time;                 // combat time it shows at
	const TriggerLog* log;
	std::wstring source;
	std::wstring target;
	int value;
	IPlayer* owner;           // of the source, for the colour
};
static std::vector<PendingLine> pending_lines;

static void play_effect(int time, ICombatUnit* unit, int* visual) {
	if (visual) unit->play_effect(time, visual);
}

void combat_visual(const Battle& battle, ICombatUnit* unit, const TriggerVisual& visual, int at) {
	if (!unit || battle.combat->is_silent()) return;
	int time = at ? at : battle.start();
	if (visual.spell) play_effect(time, unit, spell_visual(visual.spell, 0));
	if (visual.effect) {
		char* begin = (char*)visual.effect;
		char* end = begin + strlen(begin);
		EngineString name = { begin, end, end };
		play_effect(time, unit, named_visual(&name));
	}
	if (visual.animation) play_animation(unit, visual.animation);
	if (!visual.sign) return;
	// Several deaths at once ask for the same sign again: once is enough
	for (const PendingSign& sign : pending_signs) {
		if (sign.unit == unit && sign.path == visual.sign) return;
	}
	pending_signs.push_back({ battle.combat, GetTickCount(), unit, visual.sign });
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

void combat_log(const Battle& battle, const TriggerLog& log, ICombatUnit* source, ICombatUnit* target, int value) {
	if (!source || battle.combat->is_silent()) return;
	pending_lines.push_back({ battle.combat, GetTickCount(), battle.start(), &log, display_name(source),
		display_name(target), value, source->side()->owner() });
}

static std::wstring file_text(const char* path) {
	EngineString file;
	engine_string_ctor(&file, path);
	EngineWString* content = load_text(&file);
	engine_free(file.begin);
	if (!content || content->begin == content->end) {
		writeLog(ERRROR, "CombatFeedback: no text " + std::string(path));
		return std::wstring();
	}
	return std::wstring(content->begin, content->end);
}

static void replace_key(std::wstring& text, const std::wstring& key, const std::wstring& value) {
	for (size_t at = text.find(key); at != std::wstring::npos; at = text.find(key, at + value.size())) {
		text.replace(at, key.size(), value);
	}
}

static std::wstring line_text(char* manager, ICombat* combat, const PendingLine& pending) {
	std::wstring text = pending.log->text;
	replace_key(text, L"{source}", pending.source);
	replace_key(text, L"{target}", pending.target);
	replace_key(text, L"{value}", std::to_wstring(pending.value));

	// The colour the game gives its lines: this screen's player or the enemy (no screen player: the attacker's)
	IPlayer* local = *(IPlayer**)(manager + manager_local_player);
	if (!local && combat->army(0)) local = combat->army(0)->owner();
	const char* colour_name = pending.owner == local ? "LOG_PLAYER_SELF" : "LOG_PLAYER_ENEMY";
	EngineString key;
	engine_string_ctor(&key, colour_name);
	EngineWString* colour = root_text(&key);
	engine_free(key.begin);

	// A specialization's name file goes on with the hero class and a description: the name is its start
	std::wstring name = file_text(pending.log->name);
	size_t cut = name.find_first_of(L"<\r\n");
	size_t dash = name.find(L" - ");
	if (dash < cut) cut = dash;
	if (cut != std::wstring::npos) name.erase(cut);

	std::wstring line = colour && colour->begin ? std::wstring(colour->begin, colour->end) : std::wstring();
	line += name + L":<body_bright> " + text;
	return line;
}

// Inserted before the lines of its time or later, and after the lines queued here before it
static void add_log_line(char* manager, unsigned time, std::wstring line) {
	LogEntries* entries = (LogEntries*)(manager + manager_log_entries);
	if (time > 0) time--;
	LogEntry* position = entries->begin;
	while (position != entries->end && position->time <= time) position++;
	wchar_t* end = &line[0] + line.size();
	LogEntry entry = { time, { &line[0], end, end } };
	insert_log_entry(entries, position, &entry);
}

static void show_flying_sign(IArena* arena, ICombatUnit* unit, const char* path, double delay) {
	std::wstring text = file_text(path);
	if (text.empty()) return;
	IArenaView* view = (IArenaView*)dynamic_cast_object(arena, 0, RTTI_COMBAT_ARENA, RTTI_COMBAT_ARENA_VIEW, 0);
	if (!view) return;
	wchar_t* end = &text[0] + text.size();
	EngineWString sign = { &text[0], end, end };
	view->show_flying_sign((int*)&sign, unit->position_ptr(), delay, sign_duration);
}

void __fastcall combat_screen_update(char* manager) {
	if (pending_lines.empty() && pending_signs.empty()) return;
	IArena* arena = (IArena*)(manager + manager_arena);
	if (*(int*)arena != Arena_vtable_addr) return;
	ICombat* combat = arena->combat();
	if (!combat) return;
	unsigned now = GetTickCount();

	for (const PendingLine& line : pending_lines) {
		if (line.combat != combat || now - line.queued_at > queue_lifetime) continue;
		add_log_line(manager, line.time, line_text(manager, combat, line));
	}
	pending_lines.clear();

	if (pending_signs.empty()) return;
	int* clock = *(int**)(manager + manager_clock);
	if ((*(unsigned*)(manager + manager_state) & screen_busy_states) || camera_busy(clock)) return;
	std::vector<PendingSign> signs;
	signs.swap(pending_signs);
	for (size_t i = 0; i < signs.size(); i++) {
		const PendingSign& sign = signs[i];
		if (sign.combat != combat || now - sign.queued_at > queue_lifetime || engine_object_released((int*)sign.unit)) continue;
		double delay = 0.0;
		for (size_t earlier = 0; earlier < i; earlier++) {
			if (signs[earlier].unit == sign.unit) delay += sign_stagger;
		}
		show_flying_sign(arena, sign.unit, sign.path, delay);
	}
}

static const int appear_delay = 500;     // a raised stack shows this far into its visual (milliseconds)

ICombatUnit* raise_stack(Battle& battle, const HeroSide& own, ICombatUnit* dead, int type, int count,
	const std::string& name, const TriggerVisual& visual, const TriggerLog& log) {
	int cell[4] = { 0 };
	dead->position(cell);
	int death_over = battle.start();
	ICombatUnit* stack = add_stack(battle, own.army, type, count, cell[0], cell[1], name, true, death_over + appear_delay);
	if (!stack) return nullptr;
	combat_log(battle, log, own.hero_unit, stack, count);
	combat_visual(battle, stack, visual, death_over);
	return stack;
}

ICombatUnit* summon_stack(Battle& battle, const HeroSide& own, int type, int count, int offset, const TriggerLog& log) {
	ICombatUnit* stack = add_stack_at_side(battle, own.side, type, count, offset, true);
	if (stack) combat_log(battle, log, own.hero_unit, stack, stack->count());
	return stack;
}
