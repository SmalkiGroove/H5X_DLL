#include "pch.h"
#include "events/Stats.h"

// Creature attack and defense in combat (stats::creature_attack / creature_defense).

namespace stats {
	StatEvent<CreatureStat> creature_attack;
	StatEvent<CreatureStat> creature_defense;
}

void CreatureAttackFork();
void CreatureDefenseFork();

int CreatureAttack_fork = 0x008A4B5C;    // end of func_GetUnitAttack (CombatUnit +0x198, impl 0x008A4800): xor eax,eax / test ebx,ebx / setle al
int CreatureAttack_return = 0x008A4B63;
int CreatureDefense_fork = 0x008A25ED;   // end of func_GetUnitDefense (impl 0x008A22F0, from CombatUnit +0x19C): xor eax,eax / test ebx,ebx / setle al
int CreatureDefense_return = 0x008A25F4; // MasterOfFireFix.cpp hooks there

void AttackDefenseHooks_init(pugi::xml_document& doc) {
	assembly_patches.push_back({ PATCH_HOOK, CreatureAttack_fork, 7, CreatureAttackFork, 0, 0, 0 });
	assembly_patches.push_back({ PATCH_HOOK, CreatureDefense_fork, 7, CreatureDefenseFork, 0, 0, 0 });
}

static int changed(const StatEvent<CreatureStat>& event, ICombatUnit* unit, int value) {
	if (value <= 0) return value;
	ICombatHero* enemy = ((ICombatCreature*)unit)->opponent();
	CreatureStat stat = { unit, enemy ? enemy->hero() : nullptr, value };
	event.apply(stat);
	return stat.value;
}

static int __fastcall changed_attack(ICombatUnit* unit, int attack) {
	return changed(stats::creature_attack, unit, attack);
}

static int __fastcall changed_defense(ICombatUnit* unit, int defense) {
	return changed(stats::creature_defense, unit, defense);
}

// esi = creature CombatUnit subobject, ebx = final attack before the >= 0 clamp
__declspec(naked) void CreatureAttackFork() {
	__asm
	{
		mov ecx, esi
		mov edx, ebx
		call changed_attack
		mov ebx, eax

		xor eax, eax
		test ebx, ebx
		setle al
		jmp [CreatureAttack_return]
	}
}

// esi = creature complete object (vbptr at esi+4), ebx = final defense before the >= 0 clamp
__declspec(naked) void CreatureDefenseFork() {
	__asm
	{
		mov eax, dword ptr [esi + 0x4]
		mov ecx, dword ptr [eax + 0x8]
		lea ecx, dword ptr [ecx + esi + 0x4]    // CombatUnit subobject
		mov edx, ebx
		call changed_defense
		mov ebx, eax

		xor eax, eax
		test ebx, ebx
		setle al
		jmp [CreatureDefense_return]
	}
}
