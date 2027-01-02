#include "pch.h"
#include "structs/AdvMap.h"

// Fix: the advmap script function GetArtifactSetItemsCount(hero, set, equipped) counted the pieces of another set. The
// hero's piece counter it reads (IHero vtable +0x32C) is keyed by the set's position in the set list of DefaultStats, not
// by its ARTIFACT_SET_* ID. The key of the asked set is now looked up among the hero's keys through the game's set table,
// which the equip handler uses the other way round.

void ScriptSetCountFork();
int ScriptSetCount_fork = 0x005C5A10;    // lua_GetArtifactSetItemsCount: cmp [esp+20h], ebx / mov edx, [edi]
int ScriptSetCount_return = 0x005C5A16;

void ScriptSetCountFix_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, ScriptSetCount_fork, 6, ScriptSetCountFork, 0, 0, 0 });
}

// The counter at IHero +0x24C, a hash map (read by 0x00B09FD0)
struct SetPieceNode {
	SetPieceNode* next;
	int key;
};

struct SetPieceCounter {
	int unused;
	SetPieceNode** buckets;
	SetPieceNode** buckets_end;
};

// The counter key of a set, -1 (a key no set has: 0 pieces) when the hero's counter doesn't hold it
static int __fastcall set_counter_key(IWorld* world, IHero* hero, int set_id) {
	IArtifactSetTable* table = world->artifact_set_table();
	if (!table) return -1;
	SetPieceCounter* counter = (SetPieceCounter*)hero->artifact_sets();
	for (SetPieceNode** bucket = counter->buckets; bucket != counter->buckets_end; ++bucket) {
		for (SetPieceNode* node = *bucket; node; node = node->next) {
			if (table->set_id(node->key) == set_id) return node->key;
		}
	}
	return -1;
}

// ebp = the asked set ID, edi = IHero, [esp+0x14] = IWorld
__declspec(naked) void ScriptSetCountFork() {
	__asm
	{
		mov ecx, dword ptr [esp + 0x14]
		mov edx, edi
		push ebp
		call set_counter_key
		mov ebp, eax
		cmp dword ptr [esp + 0x20], ebx
		mov edx, dword ptr [edi]
		jmp [ScriptSetCount_return]
	}
}
