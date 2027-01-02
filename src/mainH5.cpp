#include "pch.h"
#include "mainH5.h"
#include <iostream>
#include <fstream>

std::vector<assembly_patch> assembly_patches;

void init_patches(pugi::xml_document& doc) {

    Scripts_init(doc);
    Pest_init(doc);                        // OK
    HeroMaxSkills_init(doc);               // OK
    LevelCurve_init(doc);                  // OK
    HeroScreenUI_init(doc);                // OK
    BattlefieldSize_init(doc);             // OK
    RemoveMapScriptCheck_init(doc);        // OK
    NetworkInterval_init(doc);             // OK
    SkipIntro_init(doc);
    // RmgTeams_init(doc);                // disabled: teams still missing in game, to resume later
    
    ArcaneRenewalFix_init(doc);            // OK
    EmpoweredArmageddon_init(doc);         // OK
    EnlightenmentForBarbsFix_init(doc);    // OK
    ImbueBalista_init(doc);                // OK
    SnareFix_init(doc);                    // OK
    RuneOfTheDragonForm_init(doc);         // OK
    CombatAIFix_init(doc);                 // OK
    AgilityFix_init(doc);                  // OK
    RetaliationStrikeFix_init(doc);        // OK
    PreparationUnlimRetalFix_init(doc);    // OK
    ColdDeathFix_init(doc);                // OK
    EliteCasters_init(doc);                // OK
    UnholyWordImmunitiesFix_init(doc);     // OK
    BookOfPowerFix_init(doc);              // OK
    MasterOfFireFix_init(doc);             // OK
    EncourageFix_init(doc);                // OK
    DemonRageSkillBuffFix_init(doc);       // OK
    PerkCreatureGiftFix_init(doc);         // OK
    EmptyWindowRectFix_init(doc);          // OK
    DocWindowSaveFix_init(doc);            // OK
    RmgGuardPoolFix_init(doc);             // OK

    HealthHooks_init(doc);                 // OK
    AttackDefenseHooks_init(doc);          // OK
    DamageHooks_init(doc);                 //
    InitiativeHooks_init(doc);             // OK
    SpeedHooks_init(doc);                  // OK
    MoraleHooks_init(doc);                 // OK
    LuckHooks_init(doc);                   // OK
    ElementalResistanceHooks_init(doc);    //
    SpellProofHooks_init(doc);             //
    SpellPenetrationHooks_init(doc);       //
    MagicDisruption_init(doc);             // OK
    SpellImmunityHooks_init(doc);          //
    ManaCostHooks_init(doc);               //
	CastAtbHooks_init(doc);                //
    SpellpowerHooks_init(doc);             //
    ElementalDamageHooks_init(doc);        //
	AbilityHooks_init(doc);                //

    HeroMovement_init(doc);                // OK
    HeroAttackDamage_init(doc);            // OK
    CovenMistressTweak_init(doc);          // OK
    MasterOfElementsTweak_init(doc);       // OK
    EmbalmerTweak_init(doc);               // OK
    StormcallerTweak_init(doc);            // OK
    OverheaterTweak_init(doc);             // OK
    ElementalistChain_init(doc);           // OK
    TemptressTweak_init(doc);              // OK
    InfantryCommanderTweak_init(doc);      // OK
    Enlightened_init(doc);                 // OK
    LoneHunterTweak_init(doc);             // OK
    JenovaStartAtb_init(doc);
    ExhausterTweak_init(doc);              // OK
	SpecBlackKnights_init(doc);            // OK

    AtbTweaks_init(doc);                   // OK
    CasterHooks_init(doc);                 //
    BattleDiveTweak_init(doc);             // OK
    EnergyChannelTweak_init(doc);          // OK
    PawStrikeTweak_init(doc);              // OK
    WhipStrikeTweak_init(doc);             // OK
    FirstAidTent_init(doc);                // OK
    BallistaCatapult_init(doc);            // OK
    TowerDamage_init(doc);                 // OK
    Fortunate_init(doc);                   // OK
    ChainHitCount_init(doc);               // OK
    SpitefulTweak_init(doc);               // OK
    Magnetism_init(doc);                   // OK

    Avengers_init(doc);                    // OK
    Artificier_init(doc);                  // OK
    Arcanism_init(doc);                    // OK
    ElementalVision_init(doc);             // OK
    PerceptionOfWeakness_init(doc);        // OK
    EnlightenmentStats_init(doc);          // OK
    ElementalWarriors_init(doc);           // OK
    OffDefFormation_init(doc);             // OK
    ChillingBones_init(doc);               // OK
    ErraticMana_init(doc);                 // OK
    WeakeningStrike_init(doc);             // OK
    SkillEffectDisable_init(doc);          // OK
    VengefulLight_init(doc);               // OK
	ExaltationTweak_init(doc);			   // OK
    TwilightTweak_init(doc);               // OK
    PariahTweak_init(doc);                 // OK
    ArcaneBrillance_init(doc);             // OK
    ColdDeathFreeze_init(doc);             // OK
    LightningTouch_init(doc);              // OK
    ThrillOfCombat_init(doc);              // OK
    ElementsVirtuoso_init(doc);            // OK
    SecretsOfDestruct_init(doc);           // OK
    Unsettle_init(doc);                    // OK
    ShockingBolts_init(doc);               // OK
    BarbarianSkillsLinks_init(doc);        // OK

    ArtfsetExpand_init(doc);               // OK
    ScriptSetCountFix_init(doc); // OK
    ScriptSharedVars_init(doc); // OK
    ArtfsetHaven_init(doc);                // OK
    ArtfsetPreserve_init(doc);             // OK
    ArtfsetInferno_init(doc);              // OK
    ArtfsetDungeon_init(doc);              // OK
    ArtfsetDwarven_init(doc);              // OK
    ArtfsetAcademy_init(doc);              // OK
    AnkhOfTheSaint_init(doc);              // OK
    GoldenGoose_init(doc);                 // OK
    TarotDeck_init(doc);                   // OK
    DragonArtifactTweaks_init(doc);        // OK
    WandOfSpellTweak_init(doc);            //
    AllSeeingCrownTweak_init(doc);         // OK
	ShieldOfCrystalIce_init(doc);          // OK
	PendantOfMastery_init(doc);            // OK
	BloodyClawNecklace_init(doc);          // OK
    MercenaryBand_init(doc);               // OK
    NoRetreat_init(doc);                   // OK
    NagaCommandersHelmet_init(doc);        // OK
    ElrathsDivineShield_init(doc);         // OK
    DragonFlameTongue_init(doc);           // OK
    SpearOfTheFrostLord_init(doc);         // OK
    PhoenixFeatherCape_init(doc);          // OK
	StartingRageHooks_init(doc);           //
    UnitSetupHooks_init(doc);              //
    Effects_init(doc);
    CombatHooks_init(doc);
    FinishCheckHooks_init(doc);
    ScreenHooks_init(doc);
    PrimaryStatHooks_init(doc);
    AdventureHooks_init(doc); // OK
    LearnGrants_init(doc);
	StaffOfTheSaint_init(doc);             // OK
	BarbarianCape_init(doc);               // OK
    RangersArmor_init(doc);                // OK
    RingOfDevastation_init(doc);           // OK
    PlumedBoots_init(doc);                 // OK
    Dragonsbane_init(doc);                 // OK
    PirateSmasher_init(doc);               // OK

    LightningStun_init(doc);               // OK
    FireBurn_init(doc);                    // OK
    IceFreeze_init(doc);                   // OK
    EarthPierce_init(doc);                 // OK
    ChainLightning_init(doc);              // OK
    Earthquake_init(doc);                  // OK
    Vulnerability_init(doc);               // OK
    Frenzy_init(doc);                      // OK
    //ConjureAtb_init(doc);                  //
    
    BaseMorale_init(doc);                  // OK
    SplitStack_init(doc);                  // OK
    TrainingGrounds_init(doc);             // OK
    BarbarianShrineExp_init(doc);          // OK
    WarMachineTier_init(doc);              // OK
    LearnWarcries_init(doc);               // OK
    GiveHeroSkill_init(doc);               // OK
    HallOfIntrigue_init(doc);              // OK
    MarketExchangeRates_init(doc);         // OK
    CombatCamera_init(doc);                // OK

    LuaChangeAtb_init(doc);                // OK
    LuaUnitAttack_init(doc);               // OK
    LuaRandom_init(doc);                   // OK
    LuaCombatFunctions_init(doc);          // OK
    LuaCastAreaSpell_init(doc);            // OK
    LuaAdvmapFunctions_init(doc);          // OK

    //DiagnosticsMP_init(doc);               // TEMPORARY: multiplayer script diagnostics
    //RmgArtifactLog_init(doc);              // TEMPORARY: rmg artifact spawn diagnostics
    //RmgGuardLog_init(doc);                 // TEMPORARY: rmg monsters spawn diagnostics
}

int main() {
    initLog();
    writeLog(INFO, "Opening game files...");

    // ########### Get mod settings
    pugi::xml_document h5_stats;

    // ########### Apply assembly patches
    writeLog(INFO, "Initialize patches");
    init_patches(h5_stats);
    writeLog(INFO, "Commence patching...");
    for (const auto& patch : assembly_patches) {
        unsigned char* byteArray = new unsigned char[128];
        switch (patch.type) {
        case PATCH_HOOK:
            JumpToFunction((void*)patch.address, patch.hookedFunction, patch.size, 0xE9);
            break;
        case HOOK_JE:
            ConditionalJumpToFunction((void*)patch.address, patch.hookedFunction, patch.size, 0x84);
            break;
        case HOOK_JNE:
            ConditionalJumpToFunction((void*)patch.address, patch.hookedFunction, patch.size, 0x85);
            break;
        case PATCH_BYTE:
            assignByteToAddress(patch.address, &patch.value_int);
            break;
        case PATCH_INT:
            assignValueToAddress((int*)patch.address, patch.value_int);
            break;
        case PATCH_NOP:
            AssignNopToAddressRange((int*)patch.address, patch.size);
            break;
        case PATCH_FLOAT:
            assignValueToAddress((float*)patch.address, patch.value_float);
            break;
        case PATCH_FLOAT_PTR:
            assignFloatPtrToAddress(reinterpret_cast<float**>(patch.address), &patch.value_float);
            break;
        case PATCH_CALL:
            JumpToFunction((void*)patch.address, patch.hookedFunction, patch.size, 0xE8);
            break;
        case PATCH_DOUBLE_PTR:
            assignDoublePtrToAddress(reinterpret_cast<double**>(patch.address), &patch.value_double);
            break;
        case PATCH_WRTE:
            DWORD oldProtect;
            if (!VirtualProtect(reinterpret_cast<LPVOID>(patch.address), patch.size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
                writeLog(ERRROR, "Cannot enable the current protection settings!");
                return false;
            }
            for (size_t i = 0; i < patch.size; i++) {
                sscanf_s(patch.value_bytes + 2 * i, "%2hhx", &byteArray[i]);
                void* memoryAddress = reinterpret_cast<void*>(patch.address);
                unsigned char* targetAddress = static_cast<unsigned char*>(memoryAddress);
                for (size_t i = 0; i < patch.size; i++) {
                    targetAddress[i] = byteArray[i];
                }
            }
            break;
        default:
            writeLog(ERRROR, " Unsupported patch type!");
            break;
        }
        delete[] byteArray;
    }
    writeLog(INFO, "Patching completeled!");
}