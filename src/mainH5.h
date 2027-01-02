#pragma once
#include "pugixml.hpp"
#include <vector>

int main();

// utility functions
bool fexists(char* path);
pugi::xml_document getXmlTree(const char* archive, const char* xml_source);
void assignByteToAddress(long addrPtr, const int* value);
void assignFloatPtrToAddress(float** addrPtr, const float* value);
void assignDoublePtrToAddress(double** addrPtr, const double* value);
void JumpToFunction(void* targetAddress, void* destinationFunction, size_t len, int patch_type);
void ConditionalJumpToFunction(void* targetAddress, void* destinationFunction, size_t len, unsigned short patch_type);
void AssignNopToAddressRange(int* hookAddress, size_t len);
double getDoubleValueFromXdb(pugi::xml_document& doc, const char* abilityName);
float getFloatValueFromXdb(pugi::xml_document& doc, const char* abilityName);
int getIntValueFromXdb(pugi::xml_document& doc, const char* abilityName);
std::string getStringValueFromXdb(pugi::xml_document& doc, const char* abilityName);

enum patch_type {
    PATCH_HOOK = 0,
    PATCH_BYTE = 1,
    PATCH_INT = 2,
    PATCH_FLOAT = 3,
    PATCH_FLOAT_PTR = 4,
    PATCH_CALL = 5,
    PATCH_WRTE = 6,
    HOOK_JE = 7,
    HOOK_JNE = 8,
    PATCH_DOUBLE = 9,
    PATCH_DOUBLE_PTR = 10,
    PATCH_NOP = 11,
};

struct assembly_patch {
    patch_type type;
    long address;
    size_t size;
    void* hookedFunction;
    int value_int;
    float value_float;
    double value_double;
    char value_bytes[128];
};

extern std::vector<assembly_patch> assembly_patches;


// patches

void Scripts_init(pugi::xml_document& doc);
void Pest_init(pugi::xml_document& doc);
void HeroMaxSkills_init(pugi::xml_document& doc);
void LevelCurve_init(pugi::xml_document& doc);
void HeroScreenUI_init(pugi::xml_document& doc);
void BattlefieldSize_init(pugi::xml_document& doc);
void RemoveMapScriptCheck_init(pugi::xml_document& doc);
void NetworkInterval_init(pugi::xml_document& doc);
void SkipIntro_apply();    // from DllMain
void SkipIntro_init(pugi::xml_document& doc);
void RmgArtifactLog_init(pugi::xml_document& doc);
void RmgGuardLog_init(pugi::xml_document& doc);
void RmgTeams_init(pugi::xml_document& doc);

void ArcaneRenewalFix_init(pugi::xml_document& doc);
void EmpoweredArmageddon_init(pugi::xml_document& doc);
void EnlightenmentForBarbsFix_init(pugi::xml_document& doc);
void ImbueBalista_init(pugi::xml_document& doc);
void SnareFix_init(pugi::xml_document& doc);
void RuneOfTheDragonForm_init(pugi::xml_document& doc);
void CombatAIFix_init(pugi::xml_document& doc);
void AgilityFix_init(pugi::xml_document& doc);
void RetaliationStrikeFix_init(pugi::xml_document& doc);
void PreparationUnlimRetalFix_init(pugi::xml_document& doc);
void ColdDeathFix_init(pugi::xml_document& doc);
void EliteCasters_init(pugi::xml_document& doc);
void UnholyWordImmunitiesFix_init(pugi::xml_document& doc);
void BookOfPowerFix_init(pugi::xml_document& doc);
void DemonRageSkillBuffFix_init(pugi::xml_document& doc);
void PerkCreatureGiftFix_init(pugi::xml_document& doc);
void MasterOfFireFix_init(pugi::xml_document& doc);
void EncourageFix_init(pugi::xml_document& doc);
void EmptyWindowRectFix_init(pugi::xml_document& doc);
void DocWindowSaveFix_init(pugi::xml_document& doc);
void RmgGuardPoolFix_init(pugi::xml_document& doc);

void HealthHooks_init(pugi::xml_document& doc);
void AttackDefenseHooks_init(pugi::xml_document& doc);
void DamageHooks_init(pugi::xml_document& doc);
void InitiativeHooks_init(pugi::xml_document& doc);
void SpeedHooks_init(pugi::xml_document& doc);
void MoraleHooks_init(pugi::xml_document& doc);
void LuckHooks_init(pugi::xml_document& doc);
void ElementalResistanceHooks_init(pugi::xml_document& doc);
void SpellProofHooks_init(pugi::xml_document& doc);
void SpellPenetrationHooks_init(pugi::xml_document& doc);
void MagicDisruption_init(pugi::xml_document& doc);
void SpellImmunityHooks_init(pugi::xml_document& doc);
void ManaCostHooks_init(pugi::xml_document& doc);
void CastAtbHooks_init(pugi::xml_document& doc);
void SpellpowerHooks_init(pugi::xml_document& doc);
void ElementalDamageHooks_init(pugi::xml_document& doc);
void ElementsVirtuoso_init(pugi::xml_document& doc);
void AbilityHooks_init(pugi::xml_document& doc);

void HeroMovement_init(pugi::xml_document& doc);
void HeroAttackDamage_init(pugi::xml_document& doc);
void CovenMistressTweak_init(pugi::xml_document& doc);
void MasterOfElementsTweak_init(pugi::xml_document& doc);
void EmbalmerTweak_init(pugi::xml_document& doc);
void StormcallerTweak_init(pugi::xml_document& doc);
void OverheaterTweak_init(pugi::xml_document& doc);
void ElementalistChain_init(pugi::xml_document& doc);
void TemptressTweak_init(pugi::xml_document& doc);
void InfantryCommanderTweak_init(pugi::xml_document& doc);
void Enlightened_init(pugi::xml_document& doc);
void LoneHunterTweak_init(pugi::xml_document& doc);
void JenovaStartAtb_init(pugi::xml_document& doc);
void ExhausterTweak_init(pugi::xml_document& doc);
void SpecBlackKnights_init(pugi::xml_document& doc);

void AtbTweaks_init(pugi::xml_document& doc);
void CasterHooks_init(pugi::xml_document& doc);
void BattleDiveTweak_init(pugi::xml_document& doc);
void EnergyChannelTweak_init(pugi::xml_document& doc);
void PawStrikeTweak_init(pugi::xml_document& doc);
void WhipStrikeTweak_init(pugi::xml_document& doc);
void FirstAidTent_init(pugi::xml_document& doc);
void BallistaCatapult_init(pugi::xml_document& doc);
void TowerDamage_init(pugi::xml_document& doc);
void Fortunate_init(pugi::xml_document& doc);
void Magnetism_init(pugi::xml_document& doc);
void ChainHitCount_init(pugi::xml_document& doc);
void SpitefulTweak_init(pugi::xml_document& doc);

void Avengers_init(pugi::xml_document& doc);
void Artificier_init(pugi::xml_document& doc);
void Arcanism_init(pugi::xml_document& doc);
void ElementalVision_init(pugi::xml_document& doc);
void PerceptionOfWeakness_init(pugi::xml_document& doc);
void EnlightenmentStats_init(pugi::xml_document& doc);
void ElementalWarriors_init(pugi::xml_document& doc);
void OffDefFormation_init(pugi::xml_document& doc);
void ChillingBones_init(pugi::xml_document& doc);
void ErraticMana_init(pugi::xml_document& doc);
void WeakeningStrike_init(pugi::xml_document& doc);
void SkillEffectDisable_init(pugi::xml_document& doc);
void VengefulLight_init(pugi::xml_document& doc);
void ExaltationTweak_init(pugi::xml_document& doc);
void TwilightTweak_init(pugi::xml_document& doc);
void PariahTweak_init(pugi::xml_document& doc);
void ArcaneBrillance_init(pugi::xml_document& doc);
void ColdDeathFreeze_init(pugi::xml_document& doc);
void LightningTouch_init(pugi::xml_document& doc);
void ThrillOfCombat_init(pugi::xml_document& doc);
void ElementsVirtuoso_init(pugi::xml_document& doc);
void SecretsOfDestruct_init(pugi::xml_document& doc);
void Unsettle_init(pugi::xml_document& doc);
void ShockingBolts_init(pugi::xml_document& doc);
void BarbarianSkillsLinks_init(pugi::xml_document& doc);

void ArtfsetExpand_init(pugi::xml_document& doc);
void ScriptSetCountFix_init(pugi::xml_document& doc);
void ScriptSharedVars_init(pugi::xml_document& doc);
void ArtfsetHaven_init(pugi::xml_document& doc);
void ArtfsetPreserve_init(pugi::xml_document& doc);
void ArtfsetInferno_init(pugi::xml_document& doc);
void ArtfsetDungeon_init(pugi::xml_document& doc);
void ArtfsetDwarven_init(pugi::xml_document& doc);
void ArtfsetAcademy_init(pugi::xml_document& doc);
void AnkhOfTheSaint_init(pugi::xml_document& doc);
void GoldenGoose_init(pugi::xml_document& doc);
void TarotDeck_init(pugi::xml_document& doc);
void DragonArtifactTweaks_init(pugi::xml_document& doc);
void WandOfSpellTweak_init(pugi::xml_document& doc);
void AllSeeingCrownTweak_init(pugi::xml_document& doc);
void ShieldOfCrystalIce_init(pugi::xml_document& doc);
void PendantOfMastery_init(pugi::xml_document& doc);
void BloodyClawNecklace_init(pugi::xml_document& doc);
void MercenaryBand_init(pugi::xml_document& doc);
void NoRetreat_init(pugi::xml_document& doc);
void NagaCommandersHelmet_init(pugi::xml_document& doc);
void ElrathsDivineShield_init(pugi::xml_document& doc);
void DragonFlameTongue_init(pugi::xml_document& doc);
void SpearOfTheFrostLord_init(pugi::xml_document& doc);
void PhoenixFeatherCape_init(pugi::xml_document& doc);
void StartingRageHooks_init(pugi::xml_document& doc);
void UnitSetupHooks_init(pugi::xml_document& doc);
void Effects_init(pugi::xml_document& doc);
void CombatHooks_init(pugi::xml_document& doc);
void FinishCheckHooks_init(pugi::xml_document& doc);
void ScreenHooks_init(pugi::xml_document& doc);
void StaffOfTheSaint_init(pugi::xml_document& doc);
void BarbarianCape_init(pugi::xml_document& doc);
void RangersArmor_init(pugi::xml_document& doc);
void RingOfDevastation_init(pugi::xml_document& doc);
void PlumedBoots_init(pugi::xml_document& doc);
void Dragonsbane_init(pugi::xml_document& doc);
void PirateSmasher_init(pugi::xml_document& doc);

void LightningStun_init(pugi::xml_document& doc);
void FireBurn_init(pugi::xml_document& doc);
void IceFreeze_init(pugi::xml_document& doc);
void EarthPierce_init(pugi::xml_document& doc);
void ChainLightning_init(pugi::xml_document& doc);
void Earthquake_init(pugi::xml_document& doc);
void Vulnerability_init(pugi::xml_document& doc);
void Frenzy_init(pugi::xml_document& doc);
void ConjureAtb_init(pugi::xml_document& doc);

void BaseMorale_init(pugi::xml_document& doc);
void SplitStack_init(pugi::xml_document& doc);
void TrainingGrounds_init(pugi::xml_document& doc);
void BarbarianShrineExp_init(pugi::xml_document& doc);
void WarMachineTier_init(pugi::xml_document& doc);
void LearnWarcries_init(pugi::xml_document& doc);
void GiveHeroSkill_init(pugi::xml_document& doc);
void HallOfIntrigue_init(pugi::xml_document& doc);
void MarketExchangeRates_init(pugi::xml_document& doc);
void CombatCamera_init(pugi::xml_document& doc);

void LuaChangeAtb_init(pugi::xml_document& doc);
void LuaUnitAttack_init(pugi::xml_document& doc);
void LuaRandom_init(pugi::xml_document& doc);
void LuaCombatFunctions_init(pugi::xml_document& doc);
void LuaCastAreaSpell_init(pugi::xml_document& doc);
void LuaAdvmapFunctions_init(pugi::xml_document& doc);
void PrimaryStatHooks_init(pugi::xml_document& doc);
void AdventureHooks_init(pugi::xml_document& doc);
void LearnGrants_init(pugi::xml_document& doc);

void DiagnosticsMP_init(pugi::xml_document& doc);
