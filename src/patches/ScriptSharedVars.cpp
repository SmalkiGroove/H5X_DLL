#include "pch.h"
#include "structs/AdvMap.h"

// Fix: the map scripts' game variables named "h5x:..." are shared with the DLL effects. In single player the map scripts
// keep their game variables in a table of the interface (adventure controller +0x8C), not in the world's, which is the one
// the effects read: the duel mode script's "h5x:duel" never reached them. GetGameVar / SetGameVar now use the world's table
// for these names (the script system of multiplayer and hotseat already uses it for every name).

void ScriptGetVarFork();
void ScriptSetVarFork();
int ScriptGetVar_fork = 0x005DEBFA;    // advmap GetGameVar: mov edx, [eax] / mov ecx, eax / call [edx+8]
int ScriptGetVar_return = 0x005DEC01;
int ScriptSetVar_fork = 0x005DEE4A;    // advmap SetGameVar: the same three instructions
int ScriptSetVar_return = 0x005DEE51;

void ScriptSharedVars_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, ScriptGetVar_fork, 7, ScriptGetVarFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, ScriptSetVar_fork, 7, ScriptSetVarFork, 0, 0, 0 });
}

// The variables table a script uses for a variable name (an engine string {begin, end})
static IVariables* __fastcall script_variables(IAdventureMap* map, const char** name) {
	if (name[1] - name[0] >= 4 && memcmp(name[0], "h5x:", 4) == 0) {
		IVariables* shared = map->world()->variables();
		if (shared) return shared;
	}
	return map->variables();
}

// eax = IAdventureMap, edi = the variable name; the table is expected in eax
__declspec(naked) void ScriptGetVarFork() {
	__asm
	{
		mov ecx, eax
		mov edx, edi
		call script_variables
		jmp [ScriptGetVar_return]
	}
}

__declspec(naked) void ScriptSetVarFork() {
	__asm
	{
		mov ecx, eax
		mov edx, edi
		call script_variables
		jmp [ScriptSetVar_return]
	}
}
