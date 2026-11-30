/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#include "StdInc.h"

#include <optional>
#include <functional>
#include <extensions/utility.hpp>
#include <reversiblebugfixes/Bugs.hpp>

#include "Vehicle.h"
#include "Garages.h"
#include "ModelIndices.h"
#include "CustomCarPlateMgr.h"
#include "Buoyancy.h"
#include "CarCtrl.h"
#include "VehicleSaveStructure.h"
#include "Radar.h"
#include "RideAnims.h"
#include "Rope.h"
#include "Ropes.h"
#include "Ragdoll/IKChainManager.h"
#include "TaskComplexEnterCarAsDriver.h"
#include "TaskComplexEnterCarAsPassenger.h"
#include "Shadows.h"
#include "PedClothesDesc.h"

auto& planeRotorDmgTimeMS = StaticRef<uint32>(0xC1CC1C);

auto& fBurstTyreMod = StaticRef<float>(0x8D34B4);                // 0.13f
auto& fBurstSpeedMax = StaticRef<float>(0x8D34B8);               // 0.3f
auto& CAR_NOS_EXTRA_SKID_LOSS = StaticRef<float>(0x8D34BC);      // 0.9f
auto& WS_TRAC_FRAC_LIMIT = StaticRef<float>(0x8D34C0);           // 0.3f
auto& WS_ALREADY_SPINNING_LOSS = StaticRef<float>(0x8D34C4);     // 0.2f
auto& fBurstBikeTyreMod = StaticRef<float>(0x8D34C8);            // 0.05f
auto& fBurstBikeSpeedMax = StaticRef<float>(0x8D34CC);           // 0.12f
auto& fTweakBikeWheelTurnForce = StaticRef<float>(0x8D34D0);     // 2.0f
auto& AUTOGYRO_ROTORSPIN_MULT = StaticRef<float>(0x8D34D4);      // 0.006f
auto& AUTOGYRO_ROTORSPIN_MULTLIMIT = StaticRef<float>(0x8D34D8); // 0.25f
auto& AUTOGYRO_ROTORSPIN_DAMP = StaticRef<float>(0x8D34DC);      // 0.997f
auto& AUTOGYRO_ROTORLIFT_MULT = StaticRef<float>(0x8D34E0);      // 4.5f
auto& AUTOGYRO_ROTORLIFT_FALLOFF = StaticRef<float>(0x8D34E4);   // 0.75f
auto& AUTOGYRO_ROTORTILT_ANGLE = StaticRef<float>(0x8D34E8);     // 0.25f
auto& ROTOR_SEMI_THICKNESS = StaticRef<float>(0x8D34EC);         // 0.05f
float* gfSpeedMult = (float*)0x8D34F8;                   // float fSpeedMult[5] = { 0.8f, 0.75f, 0.85f, 0.9f, 0.85f, 0.85f }
auto& fDamagePosSpeedShift = StaticRef<float>(0x8D3510);         // 0.4f
auto& DIFF_LIMIT = StaticRef<float>(0x8D35B4);                   // 0.8f
auto& DIFF_SPRING_MULT_X = StaticRef<float>(0x8D35B8);           // 0.05f
auto& DIFF_SPRING_MULT_Y = StaticRef<float>(0x8D35BC);           // 0.05f
auto& DIFF_SPRING_MULT_Z = StaticRef<float>(0x8D35C0);           // 0.1f
auto& DIFF_SPRING_COMPRESS_MULT = StaticRef<float>(0x8D35C4);    // 2.0f
auto& VehicleGunOffset = StaticRef<std::array<CVector, 14>>(0x8D35D4); // maybe [12]

void CVehicle::InjectHooks() {
    RH_ScopedVirtualClass(CVehicle, 0x871e80, 66);
    RH_ScopedCategory("Vehicle");

    RH_ScopedInstall(Constructor, 0x6D5F10);
    RH_ScopedInstall(Destructor, 0x6E2B40);

    RH_ScopedVMTInstall(SetModelIndex, 0x6D6A40);
    RH_ScopedVMTInstall(DeleteRwObject, 0x6D6410);
    RH_ScopedVMTInstall(SpecialEntityPreCollisionStuff, 0x6D6640);
    RH_ScopedVMTInstall(SpecialEntityCalcCollisionSteps, 0x6D0E90);
    RH_ScopedVMTInstall(SetupLighting, 0x553F20);
    RH_ScopedVMTInstall(RemoveLighting, 0x5533D0);
    RH_ScopedVMTInstall(PreRender, 0x6D6480);
    RH_ScopedVMTInstall(Render, 0x6D0E60);
    RH_ScopedVMTInstall(ProcessOpenDoor, 0x6D56C0);
    RH_ScopedVMTInstall(GetHeightAboveRoad, 0x6D63F0);
    RH_ScopedVMTInstall(CanPedStepOutCar, 0x6D1F30);
    RH_ScopedVMTInstall(CanPedJumpOutCar, 0x6D2030);
    RH_ScopedVMTInstall(GetTowHitchPos, 0x6DFB70);
    RH_ScopedVMTInstall(GetTowBarPos, 0x6DFBE0);
    RH_ScopedVMTInstall(Save, 0x5D4760, {.State = HS::RedirectToGTA });
    RH_ScopedVMTInstall(Load, 0x5D2900, {.State = HS::RedirectToGTA });

    // It can't be properly unhooked, original function assumes that CVehicle::GetVehicleAppearance doesn't spoil ECX register, and calls
    // it without making sure that the pointer in it still points to current instance. While it worked for original function, we can't
    // force the compiler to keep ECX unchanged through function execution
    RH_ScopedVMTInstall(ProcessDrivingAnims, 0x6DF4A0, { .Locked = true });

    RH_ScopedOverloadedInstall(IsPassenger, "Ped", 0x6D1BD0, bool(CVehicle::*)(CPed*) const);
    RH_ScopedOverloadedInstall(IsPassenger, "ModelID", 0x6D1C00, bool(CVehicle::*)(int32) const);
    RH_ScopedOverloadedInstall(IsDriver, "Ped", 0x6D1C40, bool(CVehicle::*)(const CPed*) const);
    RH_ScopedOverloadedInstall(IsDriver, "ModelID", 0x6D1C60, bool(CVehicle::*)(int32) const);
    RH_ScopedInstall(Shutdown, 0x6D0B40);
    RH_ScopedInstall(GetRemapIndex, 0x6D0B70);
    RH_ScopedInstall(SetRemap, 0x6D0C00);
    RH_ScopedInstall(SetCollisionLighting, 0x6D0CA0);
    RH_ScopedInstall(UpdateLightingFromStoredPolys, 0x6D0CC0);
    RH_ScopedInstall(CalculateLightingFromCollision, 0x6D0CF0);
    RH_ScopedInstall(ResetAfterRender, 0x6D0E20);
    RH_ScopedInstall(ProcessWheel, 0x6D6C00);
    RH_ScopedInstall(ApplyBoatWaterResistance, 0x6D2740);
    RH_ScopedInstall(ProcessBoatControl, 0x6DBCE0);
    RH_ScopedInstall(ChangeLawEnforcerState, 0x6D2330);
    RH_ScopedInstall(GetVehicleAppearance, 0x6D1080);
    RH_ScopedInstall(DoHeadLightBeam, 0x6E0E20);
    RH_ScopedInstall(GetPlaneNumGuns, 0x6D3F30); // ??: register problem?

    RH_ScopedInstall(CustomCarPlate_TextureCreate, 0x6D10E0);
    RH_ScopedInstall(CustomCarPlate_TextureDestroy, 0x6D1150);
    RH_ScopedInstall(CanBeDeleted, 0x6D1180);
    RH_ScopedInstall(ProcessWheelRotation, 0x6D1230);
    RH_ScopedInstall(CanVehicleBeDamaged, 0x6D1280);
    RH_ScopedInstall(ProcessDelayedExplosion, 0x6D1340);
    RH_ScopedOverloadedInstall(AddPassenger, "Auto-Seat", 0x6D13A0, bool(CVehicle::*)(CPed*));
    RH_ScopedOverloadedInstall(AddPassenger, "Fixed-Seat", 0x6D14D0, bool(CVehicle::*)(CPed*, uint8));
    RH_ScopedInstall(RemovePassenger, 0x6D1610);
    RH_ScopedInstall(SetDriver, 0x6D16A0);
    RH_ScopedInstall(RemoveDriver, 0x6D1950);
    RH_ScopedInstall(SetUpDriver, 0x6D1A50);
    RH_ScopedInstall(SetupPassenger, 0x6D1AA0);
    RH_ScopedInstall(KillPedsInVehicle, 0x6D1C80);
    RH_ScopedInstall(IsUpsideDown, 0x6D1D90);
    RH_ScopedInstall(IsOnItsSide, 0x6D1DD0);
    RH_ScopedInstall(CanPedOpenLocks, 0x6D1E20);
    RH_ScopedInstall(CanDoorsBeDamaged, 0x6D1E60);
    RH_ScopedInstall(CanPedEnterCar, 0x6D1E80);
    RH_ScopedInstall(ProcessCarAlarm, 0x6D21F0);
    RH_ScopedInstall(DestroyVehicleAndDriverAndPassengers, 0x6D2250);
    RH_ScopedInstall(IsVehicleNormal, 0x6D22F0);
    RH_ScopedInstall(IsLawEnforcementVehicle, 0x6D2370);
    RH_ScopedInstall(ExtinguishCarFire, 0x6D2460);
    RH_ScopedInstall(ActivateBomb, 0x6D24F0);
    RH_ScopedInstall(ActivateBombWhenEntered, 0x6D2570);
    RH_ScopedInstall(CarHasRoof, 0x6D25D0);
    RH_ScopedInstall(HeightAboveCeiling, 0x6D2600);
    RH_ScopedInstall(SetComponentVisibility, 0x6D2700);
    RH_ScopedInstall(SetComponentAtomicAlpha, 0x6D2960);
    RH_ScopedInstall(UpdateClumpAlpha, 0x6D2980);
    RH_ScopedInstall(UpdatePassengerList, 0x6D29E0);
    RH_ScopedInstall(PickRandomPassenger, 0x6D2A10);
    RH_ScopedInstall(AddDamagedVehicleParticles, 0x6D2A80);
    RH_ScopedInstall(MakeDirty, 0x6D2BF0);
    RH_ScopedInstall(AddWheelDirtAndWater, 0x6D2D50);
    RH_ScopedInstall(SetGettingInFlags, 0x6D3000);
    RH_ScopedInstall(SetGettingOutFlags, 0x6D3020);
    RH_ScopedInstall(ClearGettingInFlags, 0x6D3040);
    RH_ScopedInstall(ClearGettingOutFlags, 0x6D3060);
    RH_ScopedInstall(SetWindowOpenFlag, 0x6D3080);
    RH_ScopedInstall(ClearWindowOpenFlag, 0x6D30B0);
    RH_ScopedInstall(SetVehicleUpgradeFlags, 0x6D30E0);
    RH_ScopedInstall(ClearVehicleUpgradeFlags, 0x6D3210);
    RH_ScopedInstall(CreateUpgradeAtomic, 0x6D3510);
    RH_ScopedInstall(RemoveUpgrade, 0x6D3630);
    RH_ScopedInstall(GetUpgrade, 0x6D3650);
    RH_ScopedInstall(CreateReplacementAtomic, 0x6D3700);
    RH_ScopedInstall(AddReplacementUpgrade, 0x6D3830);
    RH_ScopedInstall(RemoveReplacementUpgrade, 0x6D39E0);
    RH_ScopedInstall(GetReplacementUpgrade, 0x6D3A50);
    RH_ScopedInstall(RemoveAllUpgrades, 0x6D3AB0);
    RH_ScopedInstall(GetSpareHasslePosId, 0x6D3AE0);
    RH_ScopedInstall(SetHasslePosId, 0x6D3B30);
    RH_ScopedInstall(InitWinch, 0x6D3B60);
    RH_ScopedInstall(UpdateWinch, 0x6D3B80);
    RH_ScopedInstall(RemoveWinch, 0x6D3C70);
    RH_ScopedInstall(RenderDriverAndPassengers, 0x6D3D60);
    RH_ScopedInstall(PreRenderDriverAndPassengers, 0x6D3DB0);
    RH_ScopedInstall(GetPlaneGunsAutoAimAngle, 0x6D3E00);
    RH_ScopedInstall(SetFiringRateMultiplier, 0x6D4010);
    RH_ScopedInstall(GetFiringRateMultiplier, 0x6D4090);
    RH_ScopedInstall(GetPlaneGunsRateOfFire, 0x6D40E0);
    RH_ScopedInstall(GetPlaneGunsPosition, 0x6D4290);
    RH_ScopedInstall(GetPlaneOrdnanceRateOfFire, 0x6D4590);
    RH_ScopedInstall(GetPlaneOrdnancePosition, 0x6D46E0);
    RH_ScopedInstall(SelectPlaneWeapon, 0x6D4900);
    RH_ScopedInstall(DoPlaneGunFireFX, 0x6D4AD0);
    RH_ScopedInstall(FirePlaneGuns, 0x6D4D30);
    RH_ScopedInstall(FireUnguidedMissile, 0x6D5110);
    RH_ScopedInstall(CanBeDriven, 0x6D5400);
    RH_ScopedInstall(ReactToVehicleDamage, 0x6D5490);
    RH_ScopedInstall(GetVehicleLightsStatus, 0x6D55C0);
    RH_ScopedInstall(CanPedLeanOut, 0x6D5CF0);
    RH_ScopedInstall(SetVehicleCreatedBy, 0x6D5D70);
    RH_ScopedInstall(SetupRender, 0x6D64F0);
    RH_ScopedInstall(ProcessBikeWheel, 0x6D73B0);
    RH_ScopedInstall(FindTyreNearestPoint, 0x6D7BC0);
    RH_ScopedInstall(InflictDamage, 0x6D7C90);
    RH_ScopedInstall(KillPedsGettingInVehicle, 0x6D82F0);
    RH_ScopedInstall(UsesSiren, 0x6D8470);
    RH_ScopedInstall(IsSphereTouchingVehicle, 0x6D84D0);
    RH_ScopedInstall(FlyingControl, 0x6D85F0);
    RH_ScopedInstall(BladeColSectorList<CPtrListSingleLink<CEntity*>>, 0x6DAF00);
    RH_ScopedInstall(SetComponentRotation, 0x6DBA30);
    RH_ScopedInstall(SetTransmissionRotation, 0x6DBBB0);
    RH_ScopedInstall(DoBoatSplashes, 0x6DD130);
    RH_ScopedInstall(DoSunGlare, 0x6DD6F0);
    RH_ScopedInstall(AddWaterSplashParticles, 0x6DDF60);
    RH_ScopedInstall(AddExhaustParticles, 0x6DE240);
    RH_ScopedInstall(AddSingleWheelParticles, 0x6DE880);
    RH_ScopedInstall(GetSpecialColModel, 0x6DF3D0);
    RH_ScopedInstall(RemoveVehicleUpgrade, 0x6DF930);
    RH_ScopedInstall(AddUpgrade, 0x6DFA20);
    RH_ScopedInstall(UpdateTrailerLink, 0x6DFC50);
    RH_ScopedInstall(UpdateTractorLink, 0x6E0050);
    RH_ScopedInstall(ScanAndMarkTargetForHeatSeekingMissile, 0x6E0400);
    RH_ScopedInstall(FireHeatSeakingMissile, 0x6E05C0);
    RH_ScopedInstall(PossiblyDropFreeFallBombForPlayer, 0x6E07E0);
    RH_ScopedInstall(ProcessSirenAndHorn, 0x6E0950);
    RH_ScopedInstall(DoHeadLightEffect, 0x6E0A50);
    RH_ScopedInstall(DoHeadLightReflectionSingle, 0x6E1440);
    RH_ScopedInstall(DoHeadLightReflectionTwin, 0x6E1600);
    RH_ScopedInstall(DoHeadLightReflection, 0x6E1720);
    RH_ScopedInstall(DoTailLightEffect, 0x6E1780);
    RH_ScopedInstall(DoVehicleLights, 0x6E1A60);
    RH_ScopedInstall(FillVehicleWithPeds, 0x6E2900);
    RH_ScopedInstall(DoBladeCollision, 0x6E2E50);
    RH_ScopedInstall(AddVehicleUpgrade, 0x6E3290);
    RH_ScopedInstall(SetupUpgradesAfterLoad, 0x6E3400);
    RH_ScopedInstall(GetPlaneWeaponFiringStatus, 0x6E3440);
    RH_ScopedInstall(ProcessWeapons, 0x6E3950);
    RH_ScopedInstall(DoFixedMachineGuns, 0x73F400);
    RH_ScopedInstall(FireFixedMachineGuns, 0x73DF00);
    RH_ScopedInstall(DoDriveByShootings, 0x741FD0);
    RH_ScopedInstall(ReleasePickedUpEntityWithWinch, 0x6D3CB0);
    RH_ScopedInstall(PickUpEntityWithWinch, 0x6D3CD0);
    RH_ScopedInstall(QueryPickedUpEntityWithWinch, 0x6D3CF0);
    RH_ScopedInstall(GetRopeHeightForHeli, 0x6D3D10);
    RH_ScopedInstall(SetRopeHeightForHeli, 0x6D3D30);

    RH_ScopedGlobalOverloadedInstall(SetVehicleAtomicVisibilityCB, "Object", 0x6D2690, RwObject*(*)(RwObject*, void*));
    RH_ScopedGlobalOverloadedInstall(SetVehicleAtomicVisibilityCB, "Frame", 0x6D26D0, RwFrame*(*)(RwFrame*, void*));
    RH_ScopedGlobalInstall(SetCompAlphaCB, 0x6D2950);
    RH_ScopedGlobalInstall(IsValidModForVehicle, 0x49B010);
    RH_ScopedGlobalInstall(IsVehiclePointerValid, 0x6E38F0);
    RH_ScopedGlobalInstall(RemoveUpgradeCB, 0x6D3300);
    RH_ScopedGlobalInstall(FindUpgradeCB, 0x6D3370);
    RH_ScopedGlobalOverloadedInstall(RemoveObjectsCB, "Object", 0x6D33B0, RwObject*(*)(RwObject*, void*));
    RH_ScopedGlobalOverloadedInstall(RemoveObjectsCB, "Frame", 0x6D3420, RwFrame*(*)(RwFrame*, void*));
    RH_ScopedGlobalInstall(CopyObjectsCB, 0x6D3450);
    RH_ScopedGlobalInstall(FindReplacementUpgradeCB, 0x6D3490);
    RH_ScopedGlobalInstall(RemoveAllUpgradesCB, 0x6D34D0);
}

// 0x6D5F10
CVehicle::CVehicle(eVehicleCreatedBy createdBy) : CPhysical(), m_vehicleAudio(), m_autoPilot() {
    m_bHasPreRenderEffects = true;
    SetTypeVehicle();

    m_fRawSteerAngle = 0.0f;
    m_f2ndSteerAngle = 0.0f;
    m_nCurrentGear = 1;
    m_fGearChangeCount = 0.0f;
    m_fWheelSpinForAudio = 0.0f;
    m_nCreatedBy = createdBy;
    m_nForcedRandomRouteSeed = 0;

    m_nVehicleUpperFlags = 0;
    m_nVehicleLowerFlags = 0;
    vehicleFlags.bFreebies = true;
    vehicleFlags.bIsHandbrakeOn = true;
    vehicleFlags.bEngineOn = true;
    vehicleFlags.bCanBeDamaged = true;
    vehicleFlags.bParking = false;
    vehicleFlags.bRestingOnPhysical = false;
    vehicleFlags.bCreatedAsPoliceVehicle = false;
    vehicleFlags.bVehicleCanBeTargettedByHS = true;
    vehicleFlags.bWinchCanPickMeUp = true;
    vehicleFlags.bPetrolTankIsWeakPoint = true;
    vehicleFlags.bConsideredByPlayer = true;
    vehicleFlags.bDoesProvideCover = true;
    vehicleFlags.bUsedForReplay = false;
    vehicleFlags.bDontSetColourWhenRemapping = false;
    vehicleFlags.bUseCarCheats = false;
    vehicleFlags.bHasBeenResprayed = false;
    vehicleFlags.bNeverUseSmallerRemovalRange = false;
    vehicleFlags.bDriverLastFrame = false;

    auto fRand = static_cast<float>(CGeneral::GetRandomNumber()) / static_cast<float>(RAND_MAX);
    vehicleFlags.bCanPark = fRand < 0.0F; //BUG: Seemingly never true, CGeneral::GetRandomNumber() strips the sign bit to always be 0

    CCarCtrl::UpdateCarCount(this, false);
    m_nExtendedRemovalRange = 0;
    m_fHealth = 1000.0f;
    m_pDriver = nullptr;
    m_nNumPassengers = 0;
    m_nMaxPassengers = 8;
    m_nNumGettingIn = 0;
    m_nGettingInFlags = 0;
    m_nGettingOutFlags = 0;

    m_nBombOnBoard = 0;
    m_nOverrideLights = eVehicleOverrideLightsState::NO_CAR_LIGHT_OVERRIDE;
    m_ropeType = 0;
    m_nGunsCycleIndex = 0;
    physicalFlags.bCanBeCollidedWith = true;

    m_nLastWeaponDamageType = -1;
    m_vehicleSpecialColIndex = -1;

    m_pWhoInstalledBombOnMe = nullptr;
    m_wBombTimer = 0;
    m_pWhoDetonatedMe = nullptr;
    m_nTimeWhenBlowedUp = 0;

    m_nPacMansCollected = 0;
    m_pFire = nullptr;
    m_nGunFiringTime = 0;
    m_nCopsInCarTimer = 0;
    m_nUsedForCover = 0;
    m_HornCounter = 0;
    m_HornPattern = 0;
    m_nCarHornTimer = 0;
    field_4EC = 0;
    m_pTowingVehicle = nullptr;
    m_pVehicleBeingTowed = nullptr;
    m_nTimeTillWeNeedThisCar = 0;
    m_nAlarmState = 0;
    m_nDoorLock = eCarLock::CARLOCK_UNLOCKED;
    m_nProjectileWeaponFiringTime = 0;
    m_nAdditionalProjectileWeaponFiringTime = 0;
    m_nTimeForMinigunFiring = 0;
    m_pLastDamageEntity = nullptr;
    m_pEntityWeAreOn = nullptr;
    m_fVehicleRearGroundZ = 0.0f;
    m_fVehicleFrontGroundZ = 0.0f;
    field_511 = 0;
    field_512 = 0;
    m_comedyControlState = eComedyControlState::INACTIVE;
    m_FrontCollPoly.valid = false;
    m_RearCollPoly.valid = false;
    m_pHandlingData = nullptr;
    m_nHandlingFlagsIntValue = static_cast<eVehicleHandlingFlags>(0);
    m_autoPilot.m_nTempAction = TEMPACT_NONE;
    m_autoPilot.SetCarMission(MISSION_NONE, 0);
    m_autoPilot.carCtrlFlags.bAvoidLevelTransitions = false;
    m_nRemapTxd = -1;
    m_nPreviousRemapTxd = -1;
    m_pRemapTexture = nullptr;
    m_pOverheatParticle = nullptr;
    m_pFireParticle = nullptr;
    m_pDustParticle = nullptr;
    m_pCustomCarPlate = nullptr;
    m_anUpgrades.fill(-1);
    m_fWheelScale = 1.0f;
    m_nWindowsOpenFlags = 0;
    m_nNitroBoosts = 0;
    m_nHasslePosId = 0;
    m_nVehicleWeaponInUse = CAR_WEAPON_NOT_USED;
    m_fDirtLevel = (float)((CGeneral::GetRandomNumber() % 15));
    m_nCreationTime = CTimer::GetTimeInMS();
    SetCollisionLighting(tColLighting(0x48));
}

// 0x6E2B40
CVehicle::~CVehicle() {
    CReplay::RecordVehicleDeleted(this);
    m_nAlarmState = 0;
    DeleteRwObject(); // V1053 Calling the 'DeleteRwObject' virtual function in the destructor may lead to unexpected result at runtime.
    CRadar::ClearBlipForEntity(eBlipType::BLIP_CAR, GetVehiclePool()->GetRef(this));

    if (m_pDriver) {
        m_pDriver->FlagToDestroyWhenNextProcessed();
    }


    for (const auto passenger : GetPassengers()) {
        if (passenger) {
            passenger->FlagToDestroyWhenNextProcessed();
        }
    }

    if (m_pFire) {
        m_pFire->Extinguish();
        m_pFire = nullptr;
    }

    CCarCtrl::UpdateCarCount(this, true);
    if (vehicleFlags.bIsAmbulanceOnDuty) {
        --CCarCtrl::NumAmbulancesOnDuty;
        vehicleFlags.bIsAmbulanceOnDuty = false;
    }

    if (vehicleFlags.bIsFireTruckOnDuty) {
        --CCarCtrl::NumFireTrucksOnDuty;
        vehicleFlags.bIsFireTruckOnDuty = false;
    }

    if (m_vehicleSpecialColIndex > -1) {
        m_aSpecialColVehicle[m_vehicleSpecialColIndex] = nullptr;
        m_vehicleSpecialColIndex = -1;
    }

    for (auto particle : { m_pOverheatParticle, m_pFireParticle, m_pDustParticle }) {
        if (particle) {
            g_fxMan.DestroyFxSystem(particle);
            particle = nullptr;
        }
    }

    if (m_pCustomCarPlate) {
        RwTextureDestroy(m_pCustomCarPlate);
        m_pCustomCarPlate = nullptr;
    }

    const auto iRopeInd = CRopes::FindRope(reinterpret_cast<uint32>(this) + 1);
    if (iRopeInd >= 0) {
        CRopes::GetRope(iRopeInd).Remove();
    }

    if (!physicalFlags.bRenderScorched && m_fHealth < 250.0F) {
        CDarkel::RegisterCarBlownUpByPlayer(*this, 0);
    }
}

void* CVehicle::operator new(unsigned size) {
    return GetVehiclePool()->New();
}

void CVehicle::operator delete(void* data) {
    GetVehiclePool()->Delete(static_cast<CVehicle*>(data));
}

void* CVehicle::operator new(unsigned size, int32 poolRef) {
    return GetVehiclePool()->NewAt(poolRef);
}

void CVehicle::operator delete(void* data, int32 poolRef) {
    GetVehiclePool()->Delete(static_cast<CVehicle*>(data));
}

// 0x6D6A40
void CVehicle::SetModelIndex(uint32 index) {
    CEntity::SetModelIndex(index);
    auto mi = CModelInfo::GetModelInfo(index)->AsVehicleModelInfoPtr();
    CustomCarPlate_TextureCreate(mi);
    for (auto i = 0u; i < std::size(m_anExtras); i++) {
        m_anExtras[i] = CVehicleModelInfo::ms_compsUsed[i];
    }
    m_nMaxPassengers = CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(index);
    switch (m_nModelIndex) {
    case MODEL_RCBANDIT:
    case MODEL_RCBARON:
    case MODEL_RCRAIDER:
    case MODEL_RCGOBLIN:
    case MODEL_RCTIGER:
        vehicleFlags.bIsRCVehicle = true;
        break;
    default:
        vehicleFlags.bCreatedAsPoliceVehicle = false;
        vehicleFlags.bIsRCVehicle = false;
        break;
    }

    // Set up weapons
    switch (m_nModelIndex) {
    case MODEL_RUSTLER:
    case MODEL_STUNT:
        m_nVehicleWeaponInUse = CAR_WEAPON_HEAVY_GUN;
        break;
    case MODEL_BEAGLE:
        m_nVehicleWeaponInUse = CAR_WEAPON_FREEFALL_BOMB;
        break;
    case MODEL_HYDRA:
    case MODEL_TORNADO:
        m_nVehicleWeaponInUse = CAR_WEAPON_LOCK_ON_ROCKET;
        break;
    }
}

// 0x6D6410
void CVehicle::DeleteRwObject() {
    SetRemapTexDictionary(-1);
    RemoveAllUpgrades();
    CEntity::DeleteRwObject();
}

// 0x6D6640
void CVehicle::SpecialEntityPreCollisionStuff(CPhysical* colPhysical, bool bIgnoreStuckCheck, bool& bCollisionDisabled,
    bool& bCollidedEntityCollisionIgnored, bool& bCollidedEntityUnableToMove, bool& bThisOrCollidedEntityStuck) {
    if (colPhysical->GetIsTypePed()
        && colPhysical->AsPed()->bKnockedOffBike
        && colPhysical->AsPed()->m_pVehicle == this)
    {
        bCollisionDisabled = true;
        return;
    }

    if (physicalFlags.bSubmergedInWater
        && GetStatus() != STATUS_PLAYER
        && (GetStatus() != STATUS_REMOTE_CONTROLLED && colPhysical->DoesNotCollideWithFlyers())) // BUG:? Seems like it should check for it being heli
    {
        bCollisionDisabled = true;
        return;
    }

    if (m_pEntityIgnoredCollision == colPhysical || colPhysical->m_pEntityIgnoredCollision == this) {
        bCollidedEntityCollisionIgnored = true;
        physicalFlags.bSkipLineCol = true;
        return;
    }

    if (m_pAttachedTo == colPhysical) {
        bCollidedEntityCollisionIgnored = true;
        return;
    }

    if (colPhysical->m_pAttachedTo == this) {
        bCollisionDisabled = true;
        physicalFlags.bSkipLineCol = true;
        return;
    }

    if (physicalFlags.bDisableCollisionForce && colPhysical->physicalFlags.bDisableCollisionForce) {
        bCollisionDisabled = true;
        return;
    }

    if (GetIsStuck()
        && colPhysical->GetIsTypeVehicle()
        && (colPhysical->AsVehicle()->physicalFlags.bDisableCollisionForce && !colPhysical->AsVehicle()->physicalFlags.bCollidable)
    ) {
        bCollidedEntityCollisionIgnored = true;
        physicalFlags.bSkipLineCol = true;
        return;
    }

    if (colPhysical->IsImmovable()) {
        if (bIgnoreStuckCheck)
            bCollidedEntityCollisionIgnored = true;
        else if (GetIsStuck() || colPhysical->GetIsStuck())
            bThisOrCollidedEntityStuck = true;

        return;
    }

    if (colPhysical->GetIsTypeObject())
    {
        if (colPhysical->AsObject()->IsFallenLampPost())
        {
            bCollisionDisabled = true;
            colPhysical->AsObject()->m_pEntityIgnoredCollision = this;
        }
        else
        {
            if (colPhysical->IsModelTempCollision())
            {
                bCollisionDisabled = true;
                return;
            }

            if (colPhysical->AsObject()->IsTemporary()
                || colPhysical->AsObject()->IsExploded()
                || !colPhysical->GetIsStatic())
            {
                if (IsConstructionVehicle())
                {
                    if (GetIsStuck() || colPhysical->GetIsStuck())
                        bThisOrCollidedEntityStuck = true;
                }
                else if (!colPhysical->AsObject()->CanBeSmashed() && !IsBike())
                {
                    auto tempMat = CMatrix();
                    auto* cm = colPhysical->GetColModel();
                    auto& vecMax = cm->GetBoundingBox().m_vecMax;
                    if (vecMax.x < 1.0F && vecMax.y < 1.0F && vecMax.z < 1.0F)
                    {
                        const auto vecSize = cm->GetBoundingBox().GetSize();
                        const auto vecTransformed = colPhysical->m_matrix->TransformPoint(vecSize);

                        if (GetPosition().z > vecTransformed.z)
                            bCollidedEntityCollisionIgnored = true;
                        else
                        {
                            Invert(*m_matrix, tempMat);
                            if (tempMat.TransformPoint(vecTransformed).z < 0.0F) // `m_matrix->GetUp().Dot(vecTransformed)` should work too
                                bCollidedEntityCollisionIgnored = true;
                        }
                    }
                }
            }

            if (!bCollidedEntityCollisionIgnored
                && !bCollisionDisabled
                && !bThisOrCollidedEntityStuck
                && colPhysical->GetIsStuck())
            {
                bCollidedEntityUnableToMove = true;
            }
            return;
        }
    }

    if (colPhysical->IsRCCar()) {
        bCollidedEntityCollisionIgnored = true;
        physicalFlags.bSkipLineCol = true;
        return;
    }

    if (IsRCCar() && (colPhysical->GetIsTypeVehicle() || colPhysical->GetIsTypePed())) {
        bCollidedEntityCollisionIgnored = true;
        physicalFlags.bSkipLineCol = true;
        return;
    }

    if (colPhysical == m_pTowingVehicle || colPhysical == m_pVehicleBeingTowed) {
        bThisOrCollidedEntityStuck = true;
        physicalFlags.bSkipLineCol = true;
        return;
    }

    if (colPhysical->GetIsStuck()) {
        bCollidedEntityUnableToMove = true;
        return;
    }
}

// 0x6D0E90
uint8 CVehicle::SpecialEntityCalcCollisionSteps(bool& bProcessCollisionBeforeSettingTimeStep, bool& unk2) {
    if (physicalFlags.bDisableCollisionForce)
        return 1;

    const auto fMoveSquared = m_vecMoveSpeed.SquaredMagnitude() * sq(CTimer::GetTimeStep());
    if (fMoveSquared < 0.16F)
        return 1;

    auto fMove = sqrt(fMoveSquared);
    if (!TreatAsPlayerForCollisions())
    {
        if (fMoveSquared <= 0.32F)
            fMove *= (10.0F / 4.0F);
        else
            fMove *= (10.0F / 3.0F);
    }
    else if (IsBike())
        fMove *= (10.0F / 1.5F);
    else
        fMove *= (10.0F / 2.0F);

    auto& bbox = CEntity::GetColModel()->GetBoundingBox();
    auto fLongestDir = std::fabs(DotProduct(m_vecMoveSpeed, GetForward()) * CTimer::GetTimeStep() / bbox.GetLength());
    fLongestDir = std::max(fLongestDir, std::fabs(DotProduct(m_vecMoveSpeed, GetRight()) * CTimer::GetTimeStep() / bbox.GetWidth()));
    fLongestDir = std::max(fLongestDir, std::fabs(DotProduct(m_vecMoveSpeed, GetUp()) * CTimer::GetTimeStep() / bbox.GetHeight()));

    if (IsBike())
        fLongestDir *= 1.5F;

    if (fLongestDir < 1.0F)
        bProcessCollisionBeforeSettingTimeStep = true;
    else if (fLongestDir < 2.0F)
        unk2 = true;

    return static_cast<uint8>(ceil(fMove));
}

// 0x6D6480
void CVehicle::PreRender() {
    if (!IsTrain())
        CalculateLightingFromCollision();

    PreRenderDriverAndPassengers();
    if (CModelInfo::GetModelInfo(m_nModelIndex)->m_n2dfxCount)
        CEntity::ProcessLightsForEntity();

    m_renderLights.m_bRightFront = false;
    m_renderLights.m_bLeftFront = false;
    m_renderLights.m_bRightRear = false;
    m_renderLights.m_bLeftRear = false;

    const auto fCoeff = CPhysical::GetLightingFromCol(false) * 0.4F;
    GetVehicleModelInfo()->SetEnvMapCoeff(fCoeff);
}

// 0x6D0E60
void CVehicle::Render() {
    auto* mi = GetVehicleModelInfo();
    const auto iDirtLevel = static_cast<int32>(m_fDirtLevel) & 0xF;
    CVehicleModelInfo::SetDirtTextures(mi, iDirtLevel);

    CEntity::Render();
}

// 0x553F20
bool CVehicle::SetupLighting() {
    ActivateDirectional();
    return CRenderer::SetupLightingForEntity(this);
}

// 0x5533D0
void CVehicle::RemoveLighting(bool bRemove) {
    if (!physicalFlags.bRenderScorched)
        CPointLights::RemoveLightsAffectingObject();

    SetAmbientColours();
    DeActivateDirectional();
}

// 0x6D56C0
void CVehicle::ProcessOpenDoor(CPed* ped, uint32 doorComponentId_, uint32 animGroup, uint32 animId, float fTime) {
    auto doorComponentId = (int32)doorComponentId_; // silence warns, todo: OpenDoor receives int32, why?
    eDoors iCheckedDoor = [&] {
        switch (doorComponentId) {
        case COMPONENT_DOOR_RF: return DOOR_RIGHT_FRONT;
        case COMPONENT_DOOR_LR: return DOOR_RIGHT_REAR;
        case COMPONENT_DOOR_RR: return DOOR_LEFT_FRONT;
        case COMPONENT_WING_LF: return DOOR_LEFT_REAR;
        default:
            assert(false); // Shouldn't get here
            return static_cast<eDoors>(fTime);
        }
    }();

    if (IsDoorMissing(iCheckedDoor)) {
        return;
    }

    const auto group = static_cast<AssocGroupId>(m_pHandlingData->m_nAnimGroup);
    float fAnimStart, fAnimEnd;
    switch (animId) {
    case ANIM_ID_CAR_OPEN_LHS:
    case ANIM_ID_CAR_OPEN_RHS:
    case ANIM_ID_CAR_OPEN_LHS_1:
    case ANIM_ID_CAR_OPEN_RHS_1: {
        CVehicleAnimGroupData::GetInOutTimings(group, eInOutTimingMode::OPEN_START, &fAnimStart, &fAnimEnd);
        if (fTime < fAnimStart) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, false);
        } else if (fTime > fAnimEnd) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        } else if (fTime > fAnimStart && fTime < fAnimEnd) {
            const auto fNewRatio = invLerp(fAnimStart, fAnimEnd, fTime);
            const auto fCurRatio = GetDooorAngleOpenRatio(iCheckedDoor);
            if (fCurRatio < fNewRatio) {
                OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
            }
        }

        return;
    }
    case ANIM_ID_CAR_CLOSE_LHS_0:
    case ANIM_ID_CAR_CLOSE_RHS_0:
    case ANIM_ID_CAR_CLOSE_LHS_1:
    case ANIM_ID_CAR_CLOSE_RHS_1: {
        CVehicleAnimGroupData::GetInOutTimings(group, eInOutTimingMode::CLOSE_STOP, &fAnimStart, &fAnimEnd);
        if (fTime < fAnimStart) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        } else if (fTime > fAnimEnd) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        } else if (fTime > fAnimStart && fTime < fAnimEnd) {
            const auto fNewRatio = 1.0F - invLerp(fAnimStart, fAnimEnd, fTime);
            const auto fCurRatio = GetDooorAngleOpenRatio(iCheckedDoor);
            if (fCurRatio > fNewRatio) {
                OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
            }
        }
        return;
    }
    case ANIM_ID_CAR_CLOSEDOOR_LHS_0:
    case ANIM_ID_CAR_CLOSEDOOR_RHS_0:
    case ANIM_ID_CAR_CLOSEDOOR_LHS_1:
    case ANIM_ID_CAR_CLOSEDOOR_RHS_1: {
        CVehicleAnimGroupData::GetInOutTimings(group, eInOutTimingMode::OPEN_STOP, &fAnimStart, &fAnimEnd);
        if (fTime < fAnimStart) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        } else if (fTime > fAnimEnd) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        } else if (fTime > fAnimStart && fTime < fAnimEnd) {
            const auto fNewRatio = 1.0F - invLerp(fAnimStart, fAnimEnd, fTime);
            OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
        }
        return;
    }
    case ANIM_ID_CAR_GETOUT_LHS_0:
    case ANIM_ID_CAR_GETOUT_RHS_0:
    case ANIM_ID_CAR_GETOUT_LHS_1:
    case ANIM_ID_CAR_GETOUT_RHS_1: {
        CVehicleAnimGroupData::GetInOutTimings(group, eInOutTimingMode::CLOST_START, &fAnimStart, &fAnimEnd);
        if (fTime < fAnimStart) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        } else if (fTime > fAnimEnd) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        } else if (fTime > fAnimStart && fTime < fAnimEnd) {
            const auto fNewRatio = invLerp(fAnimStart, fAnimEnd, fTime);
            const auto fCurRatio = GetDooorAngleOpenRatio(iCheckedDoor);
            if (fCurRatio < fNewRatio) {
                OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
            }
        }
        return;
    }
    case ANIM_ID_CAR_JACKEDLHS:
    case ANIM_ID_CAR_JACKEDRHS:
        if (fTime < 0.1F) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        } else if (fTime > 0.4F) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        } else if (fTime > 0.1F && fTime < 0.4F) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, (fTime - 0.1F) * (10.0F / 3.0F), true);
        }
        return;

    case ANIM_ID_CAR_FALLOUT_LHS:
    case ANIM_ID_CAR_FALLOUT_RHS:
        if (fTime < 0.1F) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        } else if (fTime > 0.4F) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        } else if (fTime > 0.1F && fTime < 0.4F) {
            OpenDoor(ped, doorComponentId, iCheckedDoor, (fTime - 0.1F) * (10.0F / 3.0F), true);
        }

        return;

    case ANIM_ID_CAR_PULLOUT_LHS:
    case ANIM_ID_CAR_PULLOUT_RHS:
    case ANIM_ID_UNKNOWN_15:
        switch (animGroup) {
        case ANIM_GROUP_STDCARAMIMS:
        case ANIM_GROUP_LOWCARAMIMS:
        case ANIM_GROUP_TRKCARANIMS:
        case ANIM_GROUP_COACHCARANIMS:
        case ANIM_GROUP_BUSCARANIMS:
        case ANIM_GROUP_CONVCARANIMS:
        case ANIM_GROUP_MTRKCARANIMS:
        case ANIM_GROUP_STDTALLCARAMIMS:
        case ANIM_GROUP_BFINJCARAMIMS:
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        }
        return;

    case ANIM_ID_CAR_ROLLOUT_LHS:
    case ANIM_ID_CAR_ROLLOUT_RHS: {
        switch (animGroup) {
        case ANIM_GROUP_STDCARAMIMS:
        case ANIM_GROUP_LOWCARAMIMS:
        case ANIM_GROUP_TRKCARANIMS:
        case ANIM_GROUP_RUSTPLANEANIMS:
        case ANIM_GROUP_COACHCARANIMS:
        case ANIM_GROUP_CONVCARANIMS:
        case ANIM_GROUP_MTRKCARANIMS:
        case ANIM_GROUP_STDTALLCARAMIMS:
        case ANIM_GROUP_BFINJCARAMIMS:
            fAnimStart = 0.01F;
            fAnimEnd = 0.1F;
            break;
        default:
            NOTSA_UNREACHABLE();
        }

        if (fTime < fAnimStart)
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        else if (fTime > fAnimEnd)
            OpenDoor(ped, doorComponentId, iCheckedDoor, 1.0F, true);
        else if (fTime > fAnimStart && fTime < fAnimEnd) {
            const auto fNewRatio = invLerp(fAnimStart, fAnimEnd, fTime);
            const auto fCurRatio = GetDooorAngleOpenRatio(iCheckedDoor);
            if (fCurRatio < fNewRatio) {
                OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
            }
        }

        return;
    }

    case ANIM_ID_CAR_ROLLDOOR: {
        float fAnimEnd2;
        switch (animGroup) {
        case ANIM_GROUP_STDCARAMIMS:
        case ANIM_GROUP_LOWCARAMIMS:
        case ANIM_GROUP_TRKCARANIMS:
        case ANIM_GROUP_RUSTPLANEANIMS:
        case ANIM_GROUP_COACHCARANIMS:
        case ANIM_GROUP_CONVCARANIMS:
        case ANIM_GROUP_MTRKCARANIMS:
        case ANIM_GROUP_STDTALLCARAMIMS:
        case ANIM_GROUP_BFINJCARAMIMS:
            fAnimStart = 0.05f;
            fAnimEnd = 0.3f;
            fAnimEnd2 = 0.475f;
            break;
        default:
            NOTSA_UNREACHABLE();
        }

        if (fTime > fAnimEnd2)
            OpenDoor(ped, doorComponentId, iCheckedDoor, 0.0F, true);
        else if (fTime > fAnimStart && fTime < fAnimEnd) {
            const auto fNewRatio = invLerp(fAnimStart, 0.2F, fTime);
            const auto fCurRatio = GetDooorAngleOpenRatio(iCheckedDoor);
            if (fCurRatio < fNewRatio) {
                OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
            }
        } else if (fTime > fAnimEnd && fTime < fAnimEnd2) {
            const auto fNewRatio = 1.0F - invLerp(fAnimEnd, fAnimEnd2, fTime);
            const auto fCurRatio = GetDooorAngleOpenRatio(iCheckedDoor);
            if (fCurRatio > fNewRatio)
                OpenDoor(ped, doorComponentId, iCheckedDoor, fNewRatio, true);
        }

        return;
    }
    }
}

// 0x6DF4A0
void CVehicle::ProcessDrivingAnims(CPed* driver, bool blend) {
    if (m_bOffscreen || !driver->IsPlayer())
        return;

    auto* radioTuneAnim = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), ANIM_ID_CAR_TUNE_RADIO);
    if (blend) {
        radioTuneAnim = CAnimManager::BlendAnimation(driver->GetRpClump(), ANIM_GROUP_DEFAULT, ANIM_ID_CAR_TUNE_RADIO, 4.0F);
    }

    if (radioTuneAnim)
        return;

    CRideAnims* usedAnims;
    if (vehicleFlags.bLowVehicle)
        usedAnims = &aDriveAnimIdsLow;
    else if (IsBoat() && !m_pHandlingData->m_bSitInBoat)
        usedAnims = &aDriveAnimIdsBoat;
    else if (CVehicleAnimGroupData::UsesKartDrivingAnims(static_cast<AssocGroupId>(m_pHandlingData->m_nAnimGroup)))
        usedAnims = &aDriveAnimIdsKart;
    else if (CVehicleAnimGroupData::UsesTruckDrivingAnims(static_cast<AssocGroupId>(m_pHandlingData->m_nAnimGroup)))
        usedAnims = &aDriveAnimIdsTruck;
    else {
        const auto fDrivingSkill = CStats::GetStatValue(eStats::STAT_DRIVING_SKILL);
        const auto fSpeed = m_vecMoveSpeed.Magnitude();
        if (fDrivingSkill < 50.0F) {
            usedAnims = fSpeed <= 0.4F ? &aDriveAnimIdsBadSlow : &aDriveAnimIdsBad;
        } else if (fDrivingSkill < 100.0F) {
            usedAnims = fSpeed <= 0.4F ? &aDriveAnimIdsStdSlow : &aDriveAnimIdsStd;
        } else {
            usedAnims = fSpeed <= 0.4F ? &aDriveAnimIdsProSlow : &aDriveAnimIdsPro;
        }
    }

    // 0x6DF620
    auto* idleAnim      = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), usedAnims->idle);
    auto* lookLeftAnim  = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), usedAnims->left);
    auto* lookRightAnim = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), usedAnims->right);
    auto* lookBackAnim  = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), usedAnims->back);

    if (!idleAnim) {
        if (RpAnimBlendClumpGetAssociation(driver->GetRpClump(), ANIM_ID_CAR_SIT)) {
            CAnimManager::BlendAnimation(driver->GetRpClump(), ANIM_GROUP_DEFAULT, usedAnims->idle, 4.0F);
        }
        return;
    }

    if (idleAnim->m_BlendAmount < 1.0F)
        return;

    if (lookBackAnim
        && CCamera::GetActiveCamera().m_nMode == eCamMode::MODE_1STPERSON
        && CCamera::GetActiveCamera().m_nDirectionWasLooking == eLookingDirection::LOOKING_DIRECTION_BEHIND
    ) {
        lookBackAnim->m_BlendDelta = -1000.0F;
    }

    // 0x6DF6DA
    auto* driveByAnim = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), ANIM_ID_DRIVEBY_L);
    if (!driveByAnim) driveByAnim = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), ANIM_ID_DRIVEBY_R);
    if (!driveByAnim) driveByAnim = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), ANIM_ID_DRIVEBYL_L);
    if (!driveByAnim) driveByAnim = RpAnimBlendClumpGetAssociation(driver->GetRpClump(), ANIM_ID_DRIVEBYL_R);

    if (!vehicleFlags.bLowVehicle
        && m_GasPedal < 0.0F
        && !driveByAnim
        && GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI
        && GetVehicleAppearance() != VEHICLE_APPEARANCE_PLANE
    ) {
        if ((CCamera::GetActiveCamera().m_nMode != eCamMode::MODE_1STPERSON
            || CCamera::GetActiveCamera().m_nDirectionWasLooking != eLookingDirection::LOOKING_DIRECTION_BEHIND)
            && (!lookBackAnim || lookBackAnim->m_BlendAmount < 1.0F && lookBackAnim->m_BlendDelta <= 0.0F)
        ) {
            CAnimManager::BlendAnimation(driver->GetRpClump(), ANIM_GROUP_DEFAULT, usedAnims->back, 4.0F);
        }
        return;
    }

    if (m_fSteerAngle == 0.0F || driveByAnim) {
        if (lookLeftAnim)  lookLeftAnim->m_BlendDelta  = -4.0F;
        if (lookRightAnim) lookRightAnim->m_BlendDelta = -4.0F;
        if (lookBackAnim)  lookBackAnim->m_BlendDelta  = -4.0F;
        return;
    }

    auto fUsedAngle = std::fabs(m_fSteerAngle / 0.61F);
    fUsedAngle = std::clamp(fUsedAngle, 0.0F, 1.0F);

    if (m_fSteerAngle < 0) {
        if (lookLeftAnim) {
            lookLeftAnim->m_BlendAmount = 0.0F;
            lookLeftAnim->m_BlendDelta  = 0.0F;
        }
        if (lookRightAnim) {
            lookRightAnim->m_BlendAmount = fUsedAngle;
            lookRightAnim->m_BlendDelta  = 0.0F;
        } else {
            CAnimManager::BlendAnimation(driver->GetRpClump(), ANIM_GROUP_DEFAULT, usedAnims->right, 4.0F);
        }
    } else {
        if (lookRightAnim) {
            lookRightAnim->m_BlendAmount = 0.0f;
            lookRightAnim->m_BlendDelta = 0.0F;
        }
        if (lookLeftAnim) {
            lookLeftAnim->m_BlendAmount = fUsedAngle;
            lookLeftAnim->m_BlendDelta = 0.0F;
        } else {
            CAnimManager::BlendAnimation(driver->GetRpClump(), ANIM_GROUP_DEFAULT, usedAnims->left, 4.0F);
        }
    }

    if (lookBackAnim) {
        lookBackAnim->m_BlendDelta = -4.0F;
    }
}

// 0x871F54// 0x6D63F0
float CVehicle::GetHeightAboveRoad() {
    return CModelInfo::GetModelInfo(m_nModelIndex)->GetColModel()->GetBoundingBox().m_vecMin.z * -1.0F;
}

// 0x6D1F30
bool CVehicle::CanPedStepOutCar(bool bIgnoreSpeedUpright) const {
    auto const fUpZ = m_matrix->GetUp().z;
    if (std::fabs(fUpZ) <= 0.1F) {
        if (std::fabs(m_vecMoveSpeed.z) > 0.05F || m_vecMoveSpeed.Magnitude2D() > 0.01F || m_vecTurnSpeed.SquaredMagnitude() > 0.0004F) { // 0.02F / 50.0f
            return false;
        }
        return true;
    }

    if (IsBoat())
        return true;

    if (bIgnoreSpeedUpright)
        return m_vecTurnSpeed.SquaredMagnitude() > 0.0004F;

    return m_vecMoveSpeed.Magnitude2D() <= 0.01F &&
           std::fabs(m_vecMoveSpeed.z) <= 0.05F &&
           m_vecTurnSpeed.SquaredMagnitude() <= 0.0004F;
}

// 0x6D2030
bool CVehicle::CanPedJumpOutCar(CPed* ped) {
    if (IsBike())
    {
        if (!HasPassengerAtSeat(0) || ped == m_apPassengers[0])
            return m_vecMoveSpeed.SquaredMagnitude2D() >= 0.07F;

        return false;
    }

    const auto fHorSpeedSquared = m_vecMoveSpeed.SquaredMagnitude2D();
    if (!IsSubPlane()
        && !IsSubHeli()
        && (!IsAutomobile() || m_matrix->GetUp().z >= 0.3F || m_nLastCollisionTime <= CTimer::GetTimeInMS() - 1000))
    {
        return fHorSpeedSquared >= 0.1F && fHorSpeedSquared <= 0.5F;
    }

    if (fHorSpeedSquared >= 0.1F)
        return true;

    if (CanPedStepOutCar(false))
        return false;

    m_vecTurnSpeed *= 0.9F; // BUG(PRONE): We are modifying vehicle move and turn speeds in function that seems that it should be const
    auto const fMoveSpeedSquared = m_vecMoveSpeed.SquaredMagnitude();
    if (fMoveSpeedSquared / 100.0F > sq(CTimer::GetTimeStep()) * sq(0.008F))
    {
        m_vecMoveSpeed *= 0.9F;
        return false;
    }

    auto fMoveMult = CTimer::GetTimeStep() / std::sqrt(fMoveSpeedSquared) * 0.016F;
    fMoveMult = std::max(0.0F, 1.0F - fMoveMult);
    m_vecMoveSpeed *= fMoveMult;
    return false;
}

// 0x871F6C// 0x6DFB70
bool CVehicle::GetTowHitchPos(CVector& outPos, bool bCheckModelInfo, CVehicle* vehicle) {
    if (!bCheckModelInfo)
        return false;

    auto const fColFront = CModelInfo::GetModelInfo(m_nModelIndex)->GetColModel()->GetBoundingBox().m_vecMax.y;
    outPos.Set(0.0F, fColFront + 1.0F, 0.0F);
    outPos = m_matrix->TransformPoint(outPos);
    return true;
}

// 0x871F70// 0x6DFBE0
bool CVehicle::GetTowBarPos(CVector& outPos, bool bCheckModelInfo, CVehicle* vehicle) {
    if (!bCheckModelInfo)
        return false;

    auto const fColRear = CModelInfo::GetModelInfo(m_nModelIndex)->GetColModel()->GetBoundingBox().m_vecMin.y;
    outPos.Set(0.0F, fColRear - 1.0F, 0.0F);
    outPos = m_matrix->TransformPoint(outPos);
    return true;
}

// 0x871F80// 0x5D4760
bool CVehicle::Save() {
    uint32 size = sizeof(CVehicleSaveStructure);
    CVehicleSaveStructure data;
    data.Construct(this);
    CGenericGameStorage::SaveDataToWorkBuffer(&size, sizeof(uint32)); // Unused, game ignores it on load and uses const value
    CGenericGameStorage::SaveDataToWorkBuffer(&data, size);
    return true;
}

// 0x871F84// 0x5D2900
bool CVehicle::Load() {
    uint32 size;
    CVehicleSaveStructure data;
    CGenericGameStorage::LoadDataFromWorkBuffer(&size, sizeof(uint32));
    CGenericGameStorage::LoadDataFromWorkBuffer(&data, sizeof(CVehicleSaveStructure)); // BUG: Should use the value readen line above this, not constant
    data.Extract(this);
    return true;
}

// 0x6D0B40
void CVehicle::Shutdown() {
    for (auto& specialColModel : m_aSpecialColModel) {
        if (specialColModel.m_pColData) {
            specialColModel.RemoveCollisionVolumes();
        }
    }
}

// -1 if no remap index
// 0x6D0B70
int32 CVehicle::GetRemapIndex() {
    auto* mi = GetVehicleModelInfo();
    if (mi->GetNumRemaps() <= 0) {
        return -1;
    }

    for (auto i = 0; i < mi->GetNumRemaps(); ++i) {
        if (mi->m_anRemapTxds[i] == m_nPreviousRemapTxd) {
            return i;
        }
    }
    return -1;
}

// 0x6D0BC0
void CVehicle::SetRemapTexDictionary(int32 txdId) {
    if (txdId != m_nPreviousRemapTxd) {
        if (txdId == -1) {
            m_pRemapTexture = nullptr;
            CTxdStore::RemoveRef(m_nPreviousRemapTxd);
            m_nPreviousRemapTxd = -1;
        }
        m_nRemapTxd = txdId;
    }
}

// index for m_awRemapTxds[] array
// 0x6D0C00
void CVehicle::SetRemap(int32 remapIndex) {
    if (remapIndex == -1) {
        SetRemapTexDictionary(-1);
    } else {
        auto const infoRemapInd = GetVehicleModelInfo()->m_anRemapTxds[remapIndex];
        SetRemapTexDictionary(infoRemapInd);
    }
}

// 0x6D0CA0
void CVehicle::SetCollisionLighting(tColLighting lighting) {
    std::ranges::fill(m_anCollisionLighting, lighting);
}

// 0x6D0CC0
void CVehicle::UpdateLightingFromStoredPolys() {
    m_anCollisionLighting[0] = m_FrontCollPoly.ligthing;
    m_anCollisionLighting[1] = m_FrontCollPoly.ligthing;

    m_anCollisionLighting[2] = m_RearCollPoly.ligthing;
    m_anCollisionLighting[3] = m_RearCollPoly.ligthing;
}

// 0x6D0CF0
void CVehicle::CalculateLightingFromCollision() {
    float fAvgLight = 0.0F;
    for (auto& colLighting : m_anCollisionLighting) {
        fAvgLight += colLighting.GetCurrentLighting();
    }

    fAvgLight /= 4.0F;
    m_fContactSurfaceBrightness = fAvgLight;

}

// 0x6D0E20
void CVehicle::ResetAfterRender() {
    RwRenderStateSet(RwRenderState::rwRENDERSTATECULLMODE, RWRSTATE(rwCULLMODECULLBACK));
    CVehicleModelInfo::ResetEditableMaterials((RpClump*)GetRwObject());

    if (IsAutomobile()) {
        auto* const mi = GetVehicleModelInfo();
        assert(mi != nullptr);
        AsAutomobile()->CustomCarPlate_AfterRenderingStop(mi);
    }
}

// 0x6D1080
eVehicleAppearance CVehicle::GetVehicleAppearance() const {
    uint32 flags = (
        m_pHandlingData->m_nModelFlags &
        (
            VEHICLE_HANDLING_MODEL_IS_BOAT |
            VEHICLE_HANDLING_MODEL_IS_PLANE |
            VEHICLE_HANDLING_MODEL_IS_HELI |
            VEHICLE_HANDLING_MODEL_IS_BIKE
        )
    );

    if (flags <= VEHICLE_HANDLING_MODEL_IS_HELI) {
        switch (flags) {
        case VEHICLE_HANDLING_MODEL_IS_HELI: return VEHICLE_APPEARANCE_HELI;
        case VEHICLE_HANDLING_MODEL_NONE:    return VEHICLE_APPEARANCE_AUTOMOBILE;
        case VEHICLE_HANDLING_MODEL_IS_BIKE: return VEHICLE_APPEARANCE_BIKE;
        default:                             return VEHICLE_APPEARANCE_NONE;
        }
    }

    if (flags == VEHICLE_HANDLING_MODEL_IS_PLANE)
        return VEHICLE_APPEARANCE_PLANE;

    if (flags != VEHICLE_HANDLING_MODEL_IS_BOAT)
        return VEHICLE_APPEARANCE_NONE;

    return VEHICLE_APPEARANCE_BOAT;
}

// returns false if vehicle model has no car plate material
// 0x6D10E0
bool CVehicle::CustomCarPlate_TextureCreate(CVehicleModelInfo* model) {
    m_pCustomCarPlate = nullptr;

    if (!model->m_pPlateMaterial) {
        return false;
    }

    if (const auto text = model->GetCustomCarPlateText()) {
        m_pCustomCarPlate = CCustomCarPlateMgr::CreatePlateTexture(text, model->m_nPlateType);
        model->SetCustomCarPlateText(text);
        model->m_nPlateType = -1;
    } else {
        m_pCustomCarPlate = RpMaterialGetTexture(model->m_pPlateMaterial);
        RwTextureAddRef(m_pCustomCarPlate);
    }

    return true;
}

// 0x6D1150
void CVehicle::CustomCarPlate_TextureDestroy() {
    if (m_pCustomCarPlate) {
        RwTextureDestroy(m_pCustomCarPlate);
        m_pCustomCarPlate = nullptr;
    }
}

// 0x6D1180
bool CVehicle::CanBeDeleted() {
    if (m_nNumGettingIn || m_nGettingOutFlags)
        return false;

    if (m_pDriver) {
        if (m_pDriver->IsCreatedByMission())
            return false;

        if (!m_pDriver->IsStateDriving() && !m_pDriver->IsStateDead())
            return false;
    }

    for (auto passenger : m_apPassengers) {
        if (passenger) {
            if (passenger->IsCreatedByMission())
                return false;

            if (!passenger->IsStateDriving() && !passenger->IsStateDead()) // OG: checked twice
                return false;
        }
    }

    switch (GetCreatedBy()) {
    case MISSION_VEHICLE:
    case PERMANENT_VEHICLE:
        return false;
    default:
        return true;
    }
}

// 0x6D1230
float CVehicle::ProcessWheelRotation(tWheelState wheelState, const CVector& arg1, const CVector& arg2, float arg3) {
    if (wheelState == WHEEL_STATE_SPINNING)
        return -1.1f;

    if (wheelState == WHEEL_STATE_FIXED)
        return 0.0f;

    const auto angle = DotProduct(arg1, arg2) / arg3;
    return -angle;
}

// 0x6D1280
bool CVehicle::CanVehicleBeDamaged(CEntity* damager, eWeaponType weapon, bool& bDamagedDueToFireOrExplosionOrBullet) {
    if (!vehicleFlags.bCanBeDamaged)
        return false;

    const auto player = FindPlayerPed();
    const auto vehicle = FindPlayerVehicle();
    if (   GetStatus() != STATUS_PLAYER
        && physicalFlags.bInvulnerable
        && damager != player
        && damager != vehicle
    ) {
        return false;
    }

    if (player && damager == player && player->m_pAttachedTo == this)
        return false;

    bDamagedDueToFireOrExplosionOrBullet = false;
    if (CanPhysicalBeDamaged(weapon, &bDamagedDueToFireOrExplosionOrBullet)) {
        return !bDamagedDueToFireOrExplosionOrBullet || GetStatus() != STATUS_PLAYER || m_fHealth >= 250.0f;
    } else {
        return false;
    }
}

// 0x6D1340
void CVehicle::ProcessDelayedExplosion() {
    if (!m_wBombTimer) {
        return;
    }

    const auto period = (int16)(CTimer::GetTimeStep() * (100.0f / 6.0f));
    m_wBombTimer = std::max(m_wBombTimer - period, 0);

    if (!m_wBombTimer) {
        BlowUpCar(m_pWhoDetonatedMe, false);
    }
}

// NOTSA
void CVehicle::ApplyTurnForceToOccupantOnEntry(CPed* passenger) {
    // Apply some turn force
    switch (m_nVehicleType) {
    case VEHICLE_TYPE_BIKE: {
        ApplyTurnForce(
            GetUp() * passenger->m_fMass / -50.f,
            GetForward() / -10.f // Behind the bike
        );
        break;
    }
    default: {
        ApplyTurnForce(
            CVector{ .0f, .0f, passenger->m_fMass / -5.f },
            CVector{ CVector2D{passenger->GetPosition() - GetPosition()}, 0.f }
        );
        break;
    }
    }
}

// 0x6D13A0
bool CVehicle::AddPassenger(CPed* passenger) {
    ApplyTurnForceToOccupantOnEntry(passenger);

    // Now, find a seat and place them into it
    const auto seats = GetMaxPassengerSeats();
    if (const auto emptySeat = rng::find(seats, nullptr); emptySeat != seats.end()) {
        *emptySeat = passenger;
        CEntity::RegisterReference(*emptySeat);
        m_nNumPassengers++;
        return true;
    }

    // No empty seats
    return false;
}

// 0x6D14D0
bool CVehicle::AddPassenger(CPed* passenger, uint8 seatIdx) {
    if (vehicleFlags.bIsBus) {
        return AddPassenger(passenger);
    }

    // Check if seat is valid
    if (seatIdx >= m_nMaxPassengers) {
        return false;
    }

    // Check if anyone is already in that seat
    if (HasPassengerAtSeat(seatIdx)) {
        return false;
    }

    // Place passenger into seat, and add ref
    m_apPassengers[seatIdx] = passenger;
    CEntity::RegisterReference(m_apPassengers[seatIdx]);
    m_nNumPassengers++;

    return true;
}

// 0x6D1610
void CVehicle::RemovePassenger(CPed* passenger) {
    if (!passenger) {
        return;
    }

    const auto RemovePassengerFromArray = [&](auto array) { /* array by-value because it's either a span or a view */
        if (const auto seatOfPsgr = rng::find(array, passenger); seatOfPsgr != array.end()) {
            CEntity::SafeCleanUpRef(*seatOfPsgr);
            *seatOfPsgr = nullptr;

            assert(m_nNumPassengers > 0); // NOTSA: Sanity check
            m_nNumPassengers--;
        }
    };
    if (IsTrain()) {
        RemovePassengerFromArray(std::span{ m_apPassengers });
    } else {
        RemovePassengerFromArray(GetMaxPassengerSeats());
    }
}

// 0x6D16A0
void CVehicle::SetDriver(CPed* driver) {
    CEntity::ChangeEntityReference(m_pDriver, driver);

    if (vehicleFlags.bFreebies && driver == FindPlayerPed()) {
        vehicleFlags.bFreebies = false;

        switch (m_nModelIndex)
        {
        case MODEL_AMBULAN: {
            FindPlayerInfo(0).AddHealth(20);
            break;
        }
        case MODEL_TAXI:
        case MODEL_CABBIE: {
            FindPlayerInfo().m_nMoney += 12;
            break;
        }
        case MODEL_ENFORCER: {
            driver->m_fArmour = std::max((float)FindPlayerInfo(0).m_nMaxArmour, driver->m_fArmour);
            break;
        }
        case MODEL_CADDY: {
            // Pirulax:
            // `driver->IsPlayer()` check is useless here, because the precondition
            // to ever reach this code is `driver == FindPlayerPed()`
            if (!driver->IsPlayer() || driver->AsPlayer()->DoesPlayerWantNewWeapon(eWeaponType::WEAPON_GOLFCLUB, true)) {
                CStreaming::RequestModel(MODEL_GOLFCLUB, STREAMING_GAME_REQUIRED);
            }
            break;
        }
        case MODEL_HOTDOG: {
            CStats::IncrementStat(STAT_CALORIES, 40.0f);
            break;
        }
        case MODEL_COPCARLA:
        case MODEL_COPCARSF:
        case MODEL_COPCARVG:
        case MODEL_COPCARRU: {
            CStreaming::RequestModel(MODEL_CHROMEGUN, STREAMING_GAME_REQUIRED);
            vehicleFlags.bFreebies = true;
            break;
        }
        default:
            break;
        }
    }

    ApplyTurnForceToOccupantOnEntry(driver);
}

// 0x6D1950
void CVehicle::RemoveDriver(bool dontTurnEngineOff) {
    SetStatus(STATUS_ABANDONED);

    if (!dontTurnEngineOff) {
        if (!m_pDriver || !m_pDriver->IsPlayer()) {
            vehicleFlags.bEngineOn = false;
        }
    }

    if (const auto playerPed = FindPlayerPed();  m_pDriver == playerPed) {
        switch (m_nModelIndex) {
        case MODEL_CADDY: {
            if (CStreaming::IsModelLoaded(MODEL_GOLFCLUB)) {
                if (playerPed->DoesPlayerWantNewWeapon(eWeaponType::WEAPON_GOLFCLUB, true)) {
                    playerPed->GiveWeapon(WEAPON_GOLFCLUB, 1, true);
                }
                CStreaming::SetModelIsDeletable(MODEL_GOLFCLUB);
            }
            break;
        }
        case MODEL_COPCARLA:
        case MODEL_COPCARSF:
        case MODEL_COPCARVG:
        case MODEL_COPCARRU: {
            if (CStreaming::IsModelLoaded(MODEL_CHROMEGUN) && vehicleFlags.bFreebies) {
                if (playerPed->DoesPlayerWantNewWeapon(eWeaponType::WEAPON_SHOTGUN, true)) {
                    playerPed->GiveWeapon(eWeaponType::WEAPON_SHOTGUN, 5, true);
                } else {
                    playerPed->GrantAmmo(eWeaponType::WEAPON_SHOTGUN, 5);
                }
                vehicleFlags.bFreebies = false;
                CStreaming::SetModelIsDeletable(MODEL_CHROMEGUN);
            }
            break;
        }
        }
    }

    CEntity::ClearReference(m_pDriver);
}

// 0x6D1A50
CPed* CVehicle::SetUpDriver(int32 gangPedType, bool createAsMale, bool createAsCriminal) {
    if (m_pDriver) {
        return m_pDriver;
    }

    if (IsCreatedBy(eVehicleCreatedBy::RANDOM_VEHICLE)) {
        CPopulation::AddPedInCar(this, true, gangPedType, 0, createAsMale, createAsCriminal);
        return m_pDriver;
    }

    return nullptr;
}

// 0x6D1AA0
CPed* CVehicle::SetupPassenger(int32 seatIdx, int32 gangPedType, bool createAsMale, bool createAsCriminal) {
    if (const auto passenger = m_apPassengers[seatIdx]) {
        return passenger;
    }

    switch (m_nModelIndex) {
    case MODEL_TAXI:
    case MODEL_CABBIE:
    case MODEL_STRETCH: {
        if (!seatIdx) {
            // RemovePassenger(m_apPassengers[0]); // Nice C*! => This does nothing, because above we've already ensured that nobody sits here!
            return nullptr;
        }
    }
    }

    const auto psgrAdded = CPopulation::AddPedInCar(this, false, gangPedType, seatIdx, createAsMale, createAsCriminal);

    const auto ShouldCheckModels = [&] {
        // unit test: https://godbolt.org/z/deqcso6WT
        switch (psgrAdded->m_nPedType) {
        case PED_TYPE_MEDIC:
        case PED_TYPE_FIREMAN:
        case PED_TYPE_COP: {
            return false;
        }
        case PED_TYPE_CRIMINAL: { // (ped_added_to_car_type != PED_TYPE_CRIMINAL || pedType < PED_TYPE_GANG8 || pedType > PED_TYPE_SPECIAL) )
            switch (gangPedType) { // pedType < PED_TYPE_GANG8 || pedType > PED_TYPE_SPECIAL)
            case PED_TYPE_GANG8:
            case PED_TYPE_GANG9:
            case PED_TYPE_GANG10:
            case PED_TYPE_DEALER:
            case PED_TYPE_MEDIC:
            case PED_TYPE_FIREMAN:
            case PED_TYPE_CRIMINAL:
            case PED_TYPE_BUM:
            case PED_TYPE_PROSTITUTE:
            case PED_TYPE_SPECIAL:
                return false;
            }
            break;
        }
        default: 
            return !IsPedTypeGang(psgrAdded->m_nPedType);
        }
        return true;
    };

    // In case of some specific ped types we make sure
    // that no occupant in the seats before the current (eg.: `seatIdx`)
    // has the same model id.
    // In case they do, the passenger that we've just added will be removed
    // and nullptr will be returned.
    if (ShouldCheckModels()) {
        const auto ProcessOccupant = [&](CPed* occupant) {
            if (occupant && occupant->m_nModelIndex == psgrAdded->m_nModelIndex) {
                RemovePassenger(psgrAdded);
                CPopulation::RemovePed(psgrAdded);
                return false;
            }
            return true;
        };

        // Not sure why this checks only up to the seat the passenger was added to, but okay.
        if (!ProcessOccupant(m_pDriver) || !rng::all_of(std::span{ m_apPassengers.data(), (size_t)seatIdx }, ProcessOccupant)) {
            return nullptr;
        }
    }

    return psgrAdded;
}

// 0x6D1BD0
bool CVehicle::IsPassenger(CPed* ped) const {
    if (!ped)
        return false;

    for (const auto& passenger : m_apPassengers) {
        if (passenger == ped) {
            return true;
        }
    }
    return false;
}

// 0x6D1C00
bool CVehicle::IsPassenger(int32 modelIndex) const {
    for (const auto& passenger : m_apPassengers) {
        if (passenger && passenger->m_nModelIndex == modelIndex) {
            return true;
        }
    }
    return false;
}

bool CVehicle::IsPedOfModelInside(eModelID model) const {
    return IsDriver(model) || IsPassenger(model);
}

bool CVehicle::IsDriver(const CPed* ped) const {
    return ped && ped == m_pDriver;
}

bool CVehicle::IsDriver(int32 modelIndex) const {
    return m_pDriver && m_pDriver->m_nModelIndex == modelIndex;
}

/*!
* @addr 0x6D1C80
* @brief Kill all peds in the vehicle, and dispatch an event as if they were killed by an explosion
*/
void CVehicle::KillPedsInVehicle() {
    const auto ProcessOccupant = [this](CPed* occupant) {
        if (occupant) {
            if (!CGameLogic::IsCoopGameGoingOn()) {
                CDarkel::RegisterKillByPlayer(*occupant, WEAPON_EXPLOSION, false, 0);
            }
            CEventVehicleDied event{ this };
            occupant->GetIntelligence()->m_eventGroup.Add(&event);
        }
    };

    ProcessOccupant(m_pDriver);
    rng::for_each(GetMaxPassengerSeats(), ProcessOccupant);
}

// 0x6D1D90
bool CVehicle::IsUpsideDown() const {
    return m_matrix->GetUp().z <= -0.9f;
}

// 0x6D1DD0
bool CVehicle::IsOnItsSide() const {
    return m_matrix->GetRight().z >= 0.8f || m_matrix->GetRight().z <= -0.8f;
}

// 0x6D1E20
bool CVehicle::CanPedOpenLocks(const CPed* ped) const {
    switch (m_nDoorLock) {
    case CARLOCK_LOCKED:
    case CARLOCK_COP_CAR:
    case CARLOCK_LOCKED_PLAYER_INSIDE:
    case CARLOCK_SKIP_SHUT_DOORS:
        return false;
    case CARLOCK_LOCKOUT_PLAYER_ONLY:
        return !ped->IsPlayer();
    default:
        return true;
    }
}

// 0x6D1E60
bool CVehicle::CanDoorsBeDamaged() const {
    // TODO: ranges::contains({...}, m_nDoorLock)
    switch (m_nDoorLock) {
    case CARLOCK_NOT_USED:
    case CARLOCK_UNLOCKED:
    case CARLOCK_SKIP_SHUT_DOORS:
        return true;
    default:
        return false;
    }
}

// 0x6D1E80
bool CVehicle::CanPedEnterCar() {
    const auto upZ = GetUp().z;
    if (IsBike() || upZ > 0.1f || upZ < -0.1f) {
        return true;
    }

    return m_vecTurnSpeed.SquaredMagnitude() <= sq(0.2f) &&
           m_vecMoveSpeed.SquaredMagnitude() <= sq(0.2f);
}

// 0x6D21F0
void CVehicle::ProcessCarAlarm() {
    switch (m_nAlarmState) {
    case 0:
    case std::numeric_limits<decltype(m_nAlarmState)>::max(): { // Doing this in case we ever the underlying type.
        return;
    }
    }

    const auto ts = (uint16)CTimer::GetTimeStepInMS();
    if (m_nAlarmState >= ts) {
        m_nAlarmState = ts;
    } else {
        m_nAlarmState = 0;
        m_HornCounter = 0;
    }
}

// 0x6D2250
void CVehicle::DestroyVehicleAndDriverAndPassengers(CVehicle* vehicle) {
    const auto ProcessOccupant = [](CPed* occupant) {
        if (occupant) {
            if (!CGameLogic::IsCoopGameGoingOn()) {
                CDarkel::RegisterKillByPlayer(*occupant, WEAPON_UNIDENTIFIED, false, 0);
            }
            occupant->FlagToDestroyWhenNextProcessed();
        }
    };

    ProcessOccupant(m_pDriver);
    rng::for_each(GetMaxPassengerSeats(), ProcessOccupant);

    CWorld::Remove(vehicle);
    delete vehicle;
}

// 0x6D22F0
bool CVehicle::IsVehicleNormal() {
    if (m_pDriver
        && !m_nNumPassengers
        && GetStatus() != STATUS_WRECKED
        && GetVehicleModelInfo()->m_nVehicleClass != VEHICLE_CLASS_IGNORE
    ) {
        return true;
    }
    return false;
}

// 0x6D2330
void CVehicle::ChangeLawEnforcerState(bool bIsEnforcer) {
    if (bIsEnforcer) {
        if (!vehicleFlags.bIsLawEnforcer) {
            vehicleFlags.bIsLawEnforcer = true;
            ++CCarCtrl::NumLawEnforcerCars;
        }
    }
    else if (vehicleFlags.bIsLawEnforcer){
        vehicleFlags.bIsLawEnforcer = false;
        --CCarCtrl::NumLawEnforcerCars;
    }
}

// 0x6D2370
bool CVehicle::IsLawEnforcementVehicle() const {
    switch (m_nModelIndex) {
    case MODEL_ENFORCER:
    case MODEL_PREDATOR:
    case MODEL_RHINO:
    case MODEL_BARRACKS:
    case MODEL_FBIRANCH:
    case MODEL_COPBIKE:
    case MODEL_FBITRUCK:
    case MODEL_COPCARLA:
    case MODEL_COPCARSF:
    case MODEL_COPCARVG:
    case MODEL_COPCARRU:
    case MODEL_SWATVAN:
        return true;
    default:
        return false;
    }
}

// unused
// 0x6D2450
bool CVehicle::ShufflePassengersToMakeSpace() {
    return true;
}

// 0x6D2460
void CVehicle::ExtinguishCarFire() {
    if (GetStatus() != STATUS_WRECKED) {
        if (m_fHealth <= 300.0f)
            m_fHealth = 300.0f;
    }

    if (m_pFire) {
        m_pFire->SetIsScript(false);
        m_pFire->Extinguish();
        m_pFire = nullptr;
    }

    if (IsAutomobile()) {
        if (AsAutomobile()->m_damageManager.GetEngineStatus() >= 225) {
            AsAutomobile()->m_damageManager.SetEngineStatus(215);
        }
        AsAutomobile()->m_fBurnTimer = 0.0f;
    }
}

// 0x6D24F0
void CVehicle::ActivateBomb() {
    switch (m_nBombOnBoard) {
    case BOMB_TIMED_NOT_ACTIVATED: {
        m_nBombOnBoard = BOMB_TIMED_ACTIVATED;
        m_wBombTimer = 7000;
        m_pWhoDetonatedMe = FindPlayerPed();
        break;
    }
    case BOMB_IGNITION: {
        m_nBombOnBoard = BOMB_IGNITION_ACTIVATED;
        break;
    }
    default: {
        return;
    }
    }
    CGarages::TriggerMessage("GA_12", -1, 3000u); // "Bomb armed"
}

// 0x6D2570
void CVehicle::ActivateBombWhenEntered() {
    if (m_pDriver) {
        if (!vehicleFlags.bDriverLastFrame && m_nBombOnBoard == BOMB_IGNITION_ACTIVATED) { // If the driver just entered and there's an ignition bomb...
            m_wBombTimer = 1000;
            m_pWhoDetonatedMe = m_pWhoInstalledBombOnMe; // NOTE: `m_pWhoInstalledBombOnMe` isn't set in `ActivateBomb` weird...
            CEntity::RegisterReference(m_pWhoDetonatedMe);
        }
    }
    vehicleFlags.bDriverLastFrame = m_pDriver != nullptr;
}

// 0x6D25D0
bool CVehicle::CarHasRoof() {
    return !m_pHandlingData->m_bConvertible || !m_anExtras[0] || !m_anExtras[1];
}

// 0x6D2600
float CVehicle::HeightAboveCeiling(float height, eFlightModel flightModel) {
    switch (flightModel) {
    case eFlightModel::FLIGHTMODEL_RCPLANE:
    case eFlightModel::FLIGHTMODEL_RCHELI: {
        if (height >= 500.f) {
            if (height < 950.f) {
                return height - 500.f;
            }

            if (height >= 1500.f) {
                return (height - 1000.f) + 500.f;
            }
        }
        return -1.f;
    }
    default: {
        // Originally this was the condition used, but it's ugly
        // Leaving here to make sure it all works as expectd
        assert(!(((int)flightModel - 1) <= 1));

        if (height < 800.f)
            return -1.f;
        return height - 800.f;
    }
    }
}

// 0x6D2690
RwObject* SetVehicleAtomicVisibilityCB(RwObject* object, void* data) {
    assert(RwObjectGetType(object) == rpATOMIC);
    const auto atomic      = reinterpret_cast<RpAtomic*>(object);
    const auto toSet = std::bit_cast<eAtomicComponentFlag>(data);
    if (const auto current = CVisibilityPlugins::GetUserValue(atomic) & ATOMIC_MASK; current != ATOMIC_NONE) {
        RpAtomicSetFlags(atomic, current != toSet ? 0 : rpATOMICRENDER);
    }
    return object;
}

// 0x6D26D0
RwFrame* SetVehicleAtomicVisibilityCB(RwFrame* frame, void* data) {
    RwFrameForAllObjects(frame, SetVehicleAtomicVisibilityCB, data);
    RwFrameForAllChildren(frame, SetVehicleAtomicVisibilityCB, data);
    return frame;
}

// 0x6D2700
void CVehicle::SetComponentVisibility(RwFrame* component, uint32 visibilityState) { // see eAtomicComponentFlag
    assert(visibilityState == ATOMIC_NONE || visibilityState == ATOMIC_OK || visibilityState == ATOMIC_DAMAGED);
    if (component) {
        if (visibilityState == eAtomicComponentFlag::ATOMIC_DAMAGED) {
            vehicleFlags.bIsDamaged = true;
        }
        RwFrameForAllObjects(component, SetVehicleAtomicVisibilityCB, reinterpret_cast<void*>(visibilityState));
        RwFrameForAllChildren(component, SetVehicleAtomicVisibilityCB, reinterpret_cast<void*>(visibilityState));
    }
}

// 0x6D2740
void CVehicle::ApplyBoatWaterResistance(tBoatHandlingData* boatHandling, float fImmersionDepth) {
    float fSpeedMult = sq(fImmersionDepth) * m_pHandlingData->m_fSuspensionForceLevel * m_fMass / 1000.0F;
    if (m_nModelIndex == MODEL_SKIMMER) {
        fSpeedMult *= 30.0F;
    }

    auto fMoveDotProduct = DotProduct(m_vecMoveSpeed, GetForward());
    fSpeedMult *= sq(fMoveDotProduct) + 0.05F;
    fSpeedMult += 1.0F;
    fSpeedMult = std::fabs(fSpeedMult);
    fSpeedMult = 1.0F / fSpeedMult;

    float fUsedTimeStep = CTimer::GetTimeStep() * 0.5F;
    auto vecSpeedMult = Pow(boatHandling->m_vecMoveRes * fSpeedMult, fUsedTimeStep);

    CVector vecMoveSpeedMatrixDotProduct = GetMatrix().InverseTransformVector(m_vecMoveSpeed);
    m_vecMoveSpeed = vecMoveSpeedMatrixDotProduct * vecSpeedMult;

    auto fMassMult = (vecSpeedMult.y - 1.0F) * m_vecMoveSpeed.y * m_fMass;
    CVector vecTransformedMoveSpeed = GetMatrix().TransformVector(m_vecMoveSpeed);
    m_vecMoveSpeed = vecTransformedMoveSpeed;

    auto vecDown = GetUp() * -1.0F;
    auto vecTurnForce = GetForward() * fMassMult;
    ApplyTurnForce(vecTurnForce, vecDown);

    if (m_vecMoveSpeed.z <= 0.0F)
        m_vecMoveSpeed.z *= ((1.0F - vecSpeedMult.z) * 0.5F + vecSpeedMult.z);
    else
        m_vecMoveSpeed.z *= vecSpeedMult.z;
}

// 0x6D2950
RpMaterial* SetCompAlphaCB(RpMaterial* material, void* data) {
    material->color.alpha = static_cast<uint8>(reinterpret_cast<uintptr>(data));
    return material;
}

// 0x6D2960
void CVehicle::SetComponentAtomicAlpha(RpAtomic* atomic, int32 alpha) {
    auto geometry = atomic->geometry;
    geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    RpGeometryForAllMaterials(geometry, SetCompAlphaCB, reinterpret_cast<void*>(alpha));
}

CVehicleModelInfo* CVehicle::GetVehicleModelInfo() const {
    return CModelInfo::GetModelInfo(m_nModelIndex)->AsVehicleModelInfoPtr();
}

CVector CVehicle::GetDummyPositionObjSpace(eVehicleDummy dummy) const {
    return GetVehicleModelInfo()->GetModelDummyPosition(dummy);
}

// if bWorldSpace is true, returns the position in world-space
// otherwise in model-space
CVector CVehicle::GetDummyPosition(eVehicleDummy dummy, bool bWorldSpace) {
    CVector pos = GetDummyPositionObjSpace(dummy);
    if (bWorldSpace)
        pos = GetMatrix().TransformPoint(pos); // transform to world-space
    return pos;
}

// 0x6D2980
void CVehicle::UpdateClumpAlpha() {
    const auto GetAlphaToSet = [this] {
        const auto curr = CVisibilityPlugins::GetClumpAlpha(GetRpClump());
        if (vehicleFlags.bFadeOut) {
            return std::max(0, curr - 8);
        } else if (curr < 255) {
            return std::min(255, curr + 16);
        }
        return 255;
    };
    CVisibilityPlugins::SetClumpAlpha(GetRpClump(), GetAlphaToSet());
}

// 0x6D29E0
void CVehicle::UpdatePassengerList() {
    // No sure what's the point of this
    // It checks if there should be any passengers
    // If there's none only then it sets the number of them to 0.. weird.
    if (m_nNumPassengers) {
        if (rng::all_of(m_apPassengers, [](auto&& p) { return p == nullptr; })) {
            m_nNumPassengers = 0;
        }
    }
}

// 0x6D2A10
CPed* CVehicle::PickRandomPassenger() {
    // TODO: Add a function for this to random.hpp

    const auto rnd = CGeneral::GetRandomNumberInRange(0u, std::size(m_apPassengers));
    for (auto i = 0u; i < std::size(m_apPassengers); i++) {
        if (const auto psgr = m_apPassengers[(rnd + i) % std::size(m_apPassengers)]) {
            return psgr;
        }
    }

    return nullptr;
}

// 0x6D2A80
void CVehicle::AddDamagedVehicleParticles() {
    if (IsSubPlane())
        return;

    if (m_fHealth >= 650.0f || m_fHealth < 250.0f || physicalFlags.bSubmergedInWater) {
        FxSystem_c::SafeKillAndClear(m_pOverheatParticle);
        return;
    }

    auto* const matrix = GetRpClump()
        ? RwFrameGetMatrix(RpClumpGetFrame(GetRpClump()))
        : nullptr;

    if (!m_pOverheatParticle && matrix) {
        m_pOverheatParticle = g_fxMan.CreateFxSystem(
            m_pHandlingData->m_transmissionData.m_nEngineType == 'E'
                ? "overheat_car_electric"
                : "overheat_car",
            GetVehicleModelInfo()->GetModelDummyPosition(DUMMY_ENGINE),
            matrix,
            false
        );
        if (m_pOverheatParticle) {
            m_pOverheatParticle->Play();
        }
    }

    if (m_pOverheatParticle) {
        m_pOverheatParticle->SetConstTime(1u, 1.0f - (m_fHealth - 250.0f) / 400.0f);
        CVector velocity = m_vecMoveSpeed * 50.0f;
        m_pOverheatParticle->SetVelAdd(velocity);
    }
}

// 0x6D2BF0
void CVehicle::MakeDirty(CColPoint& colPoint) {
    if (g_surfaceInfos.IsWater(colPoint.m_nSurfaceTypeB) || CWeather::IsRainy()) {
        if (m_fDirtLevel <= 1.0f) {
            return;
        }
        m_fDirtLevel = m_fDirtLevel - CTimer::GetTimeStep() * 0.01f;
        return;
    }

    if (g_surfaceInfos.MakesCarDirty(colPoint.m_nSurfaceTypeB)) {
        if (m_vecMoveSpeed.Magnitude2D() <= 0.06f) {
            return;
        }
        m_fDirtLevel = std::clamp(m_fDirtLevel + CTimer::GetTimeStep() * 0.003f, m_fDirtLevel, 15.0f); // todo: check
        return;
    }

    if (g_surfaceInfos.MakesCarClean(colPoint.m_nSurfaceTypeB)) {
        if (m_vecMoveSpeed.Magnitude2D() <= 0.04f || m_fDirtLevel <= 4.0f) {
            return;
        }
        m_fDirtLevel = std::clamp(m_fDirtLevel - CTimer::GetTimeStepInSeconds(), 4.0f, m_fDirtLevel); // todo: check
    }
}

// 0x6D2D50
bool CVehicle::AddWheelDirtAndWater(CColPoint& colPoint, bool isProduceWheelDrops, bool isWheelsSpinning, bool isWheelInWater) {
    if (!isProduceWheelDrops && !g_surfaceInfos.IsSand(colPoint.m_nSurfaceTypeB)) {
        return false;
    }

    if (isWheelInWater) {
        g_fx.AddWheelSpray(this, colPoint.m_vecPoint, isWheelsSpinning, true, m_fContactSurfaceBrightness);
        return false;
    }

    const auto CreateFxForSurface = [&](auto CheckSurface, auto AddFx) {
        if ((g_surfaceInfos.*CheckSurface)(colPoint.m_nSurfaceTypeB)) {
            (g_fx.*AddFx)(this, colPoint.m_vecPoint, isWheelsSpinning, m_fContactSurfaceBrightness);
            return true;
        }
        return false;
    };
    if (CreateFxForSurface(&SurfaceInfos_c::CreatesWheelGrass,  &Fx_c::AddWheelGrass)) {
        return false;
    }
    if (CreateFxForSurface(&SurfaceInfos_c::CreatesWheelGravel, &Fx_c::AddWheelGravel)) {
        return true;  // The only odd one, wonder why
    }
    if (CreateFxForSurface(&SurfaceInfos_c::CreatesWheelMud, &Fx_c::AddWheelMud)) {
        return false;
    }
    // Wet roads randomly skip dust and sand. Either way, their surfaces don't get to the spray check
    const auto CreateDryFxForSurface = [&](auto CheckSurface, auto AddFx) {
        if ((g_surfaceInfos.*CheckSurface)(colPoint.m_nSurfaceTypeB)) {
            if (CWeather::WetRoads <= 0.0f || CGeneral::GetRandomNumberInRange(CWeather::WetRoads, 1.01f) <= 0.5f) {
                (g_fx.*AddFx)(this, colPoint.m_vecPoint, isWheelsSpinning, m_fContactSurfaceBrightness);
            }
            return true;
        }
        return false;
    };
    if (CreateDryFxForSurface(&SurfaceInfos_c::CreatesWheelDust, &Fx_c::AddWheelDust)) {
        return false;
    }
    if (CreateDryFxForSurface(&SurfaceInfos_c::CreatesWheelSand, &Fx_c::AddWheelSand)) {
        return false;
    }
    if (CWeather::WetRoads > 0.4f && !CCullZones::CamNoRain()) {
        if (g_surfaceInfos.CreatesWheelSpray(colPoint.m_nSurfaceTypeB)) {
            g_fx.AddWheelSpray(this, colPoint.m_vecPoint, isWheelsSpinning, false, m_fContactSurfaceBrightness);
            return false;
        }
    }
    return true;
}

// 0x6D3000
void CVehicle::SetGettingInFlags(uint8 doorId) {
    m_nGettingInFlags |= doorId;
}

// 0x6D3020
void CVehicle::SetGettingOutFlags(uint8 doorId) {
    m_nGettingOutFlags |= doorId;
}

// 0x6D3040
void CVehicle::ClearGettingInFlags(uint8 doorId) {
    m_nGettingInFlags &= ~doorId;
}

// 0x6D3060
void CVehicle::ClearGettingOutFlags(uint8 doorId) {
    m_nGettingOutFlags &= ~doorId;
}

// 0x6D3080
void CVehicle::SetWindowOpenFlag(uint8 doorId) {
    auto frameFromId = CClumpModelInfo::GetFrameFromId(GetRpClump(), doorId);
    if (frameFromId) {
        RwFrameForAllObjects(frameFromId, CVehicleModelInfo::SetAtomicFlagCB, (void*)eAtomicComponentFlag::ATOMIC_DONT_RENDER_ALPHA);
    }
}

// 0x6D30B0
void CVehicle::ClearWindowOpenFlag(uint8 doorId) {
    auto frameFromId = CClumpModelInfo::GetFrameFromId(GetRpClump(), doorId);
    if (frameFromId) {
        RwFrameForAllObjects(frameFromId, CVehicleModelInfo::ClearAtomicFlagCB, (void*)eAtomicComponentFlag::ATOMIC_DONT_RENDER_ALPHA);
    }
}

// 0x6D30E0
bool CVehicle::SetVehicleUpgradeFlags(int32 upgradeModelIndex, int32 modId, int32& resultModelIndex) {
    // At the one and only place this function is called from
    // componentIndex == CModelInfo::GetModelInfo(upgradeModelIndex)->AsVehicleModelInfo().CarMod
    // Now, I'm not sure what value it has, so..

    switch (modId) {
    case UPGRADE_HYDRAULICS: {
        if (handlingFlags.bHydraulicInst) {
            resultModelIndex = upgradeModelIndex;
        }

        handlingFlags.bHydraulicInst = true;
        m_nFakePhysics = false;
        m_vecMoveSpeed.z = 0.0f;

        return true;
    }
    case UPGRADE_NITRO: {
        if (!IsAutomobile()) {
            return false;
        }

        const auto GetNitroValue = [&]() -> int8 {
            if (upgradeModelIndex == ModelIndices::MI_NITRO_BOTTLE_LARGE) {
                return 5;
            } else if (upgradeModelIndex == ModelIndices::MI_NITRO_BOTTLE_DOUBLE) {
                return 10;
            }
            return 2;
        };

        if (handlingFlags.bNosInst) {
            resultModelIndex = ModelIndices::MI_NITRO_BOTTLE_SMALL;
        }

        AsAutomobile()->NitrousControl(GetNitroValue());

        return GetModelInfo()->AsVehicleModelInfoPtr()->m_pVehicleStruct->m_aUpgrades[UPGRADE_NITRO].m_nParentComponentId < 0;
    }
    case UPGRADE_STEREO: {
        if (m_vehicleAudio.m_AuSettings.RadioType != AE_RT_CIVILIAN || vehicleFlags.bUpgradedStereo) {
            resultModelIndex = upgradeModelIndex;
            return true;
        }

        auto& bs = m_vehicleAudio.m_AuSettings.BassSetting;
        switch (bs) {
        case eBassSetting::CUT:    bs = eBassSetting::NORMAL; break;
        case eBassSetting::NORMAL: bs = eBassSetting::BOOST;  break;
        case eBassSetting::BOOST:  return true;
        }
        AudioEngine.SetRadioBassSetting(bs);

        vehicleFlags.bUpgradedStereo = true;

        return true;
    }
    default: {
        return false;
    }
    }
}

// 0x6D3210
bool CVehicle::ClearVehicleUpgradeFlags(int32 arg0, int32 modId) {
    // See `SetVehicleUpgradeFlags` for a comment on what `componentIndex` is

    switch (modId) {
    case UPGRADE_STEREO: { // 0x6D3270
        if (m_vehicleAudio.m_AuSettings.RadioType != AE_RT_CIVILIAN && vehicleFlags.bUpgradedStereo) {
            auto& bs = m_vehicleAudio.m_AuSettings.BassSetting;
            switch (bs) {
            case eBassSetting::BOOST:  bs = eBassSetting::NORMAL; break;
            case eBassSetting::NORMAL: bs = eBassSetting::CUT;    break;
            }
            AudioEngine.SetRadioBassSetting(bs);
            vehicleFlags.bUpgradedStereo = false;
        }
        return true;
    }
    case UPGRADE_NITRO: { // 0x6D32C6
        if (!IsAutomobile()) {
            return false;
        }

        AsAutomobile()->NitrousControl(-1);

        return GetModelInfo()->AsVehicleModelInfoPtr()->m_pVehicleStruct->m_aUpgrades[UPGRADE_NITRO].m_nParentComponentId < 0;
    }
    case UPGRADE_HYDRAULICS: { // 0x6D321C
        if (handlingFlags.bHydraulicInst) {
            auto& specColIdx = m_vehicleSpecialColIndex;
            if (specColIdx > -1) {
                m_aSpecialColVehicle[specColIdx] = nullptr;
                specColIdx = -1;

                SetupSuspensionLines();
                m_nFakePhysics = false;
                m_vecMoveSpeed.z = .02f;
            }
        }
        handlingFlags.bHydraulicInst = false;
        return true;
    }
    default: {
        return false;
    }
    }
}

// 0x6D3300
RpAtomic* RemoveUpgradeCB(RpAtomic* atomic, void* data) {
    if (CVisibilityPlugins::GetAtomicId(atomic) & eAtomicComponentFlag::ATOMIC_UPGRADE) {
        const auto upgradeId = static_cast<uint8>(reinterpret_cast<uintptr>(data));
        const auto mi = CVisibilityPlugins::GetModelInfo(atomic);
        if (upgradeId == mi->CarMod && !mi->bUsesVehDummy) {
            const auto frame = RpAtomicGetFrame(atomic);
            RpClumpRemoveAtomic(RpAtomicGetClump(atomic), atomic);
            RpAtomicDestroy(atomic);
            RwFrameDestroy(frame);
            if (mi) {
                mi->RemoveRef();
            }
        }
    }
    return atomic;
}

// 0x6D3370
RpAtomic* FindUpgradeCB(RpAtomic* atomic, void* data) {
    const auto compSearchStruct = reinterpret_cast<tCompSearchStructById*>(data);
    if (!(CVisibilityPlugins::GetAtomicId(atomic) & eAtomicComponentFlag::ATOMIC_UPGRADE)
      || compSearchStruct->m_nId != CVisibilityPlugins::GetModelInfo(atomic)->CarMod)
    {
        return atomic;
    }
    compSearchStruct->m_pFrame = reinterpret_cast<RwFrame*>(atomic);
    return nullptr;
}

// 0x6D33B0
RwObject* RemoveObjectsCB(RwObject* object, void* data) {
    if (RwObjectGetType(object) == rpATOMIC) {
        const auto atomic = reinterpret_cast<RpAtomic*>(object);
        const int32 atomicFlags = CVisibilityPlugins::GetAtomicId(atomic);
        *reinterpret_cast<int32*>(data) = atomicFlags;
        if (!(atomicFlags & eAtomicComponentFlag::ATOMIC_UPGRADE)) {
            const auto mi = CVisibilityPlugins::GetModelInfo(atomic);
            const auto parentFrame = RwFrameGetParent(object);
            RpClumpRemoveAtomic(atomic->clump, atomic);
            RpAtomicDestroy(atomic);
            if (!CVisibilityPlugins::GetFrameHierarchyId(parentFrame)) {
                RwFrameDestroy(parentFrame);
            }
            if (mi) {
                mi->RemoveRef();
            }
        }
    }
    return object;
}

// 0x6D3420
RwFrame* RemoveObjectsCB(RwFrame* frame, void* data) {
    RwFrameForAllObjects(frame, RemoveObjectsCB, data);
    RwFrameForAllChildren(frame, RemoveObjectsCB, data);
    return frame;
}

// 0x6D3450
static auto& CopyObjectsCB_TargetClump = StaticRef<RpClump*>(0xC1CB58);
RwObject* CopyObjectsCB(RwObject* object, void* data) {
    const auto frame = (RwFrame*)data;

    if (RwObjectGetType(object) == rpATOMIC) {
        const auto atomic = (RpAtomic*)object;
        const auto clone = RpAtomicClone(atomic);
        RpClumpAddAtomic(CopyObjectsCB_TargetClump, clone);
        RpAtomicSetFrame(clone, frame);
    }

    return object;
}

// 0x6D3490
RwObject* FindReplacementUpgradeCB(RwObject* object, void* data) {
    const auto atomic = reinterpret_cast<RpAtomic*>(object);
    const auto compSearchStruct = reinterpret_cast<tCompSearchStructById*>(data);
    if (RwObjectGetType(object) != rpATOMIC ||
        CVisibilityPlugins::GetAtomicId(atomic) & eAtomicComponentFlag::ATOMIC_UPGRADE ||
        CVisibilityPlugins::GetModelInfoIndex(atomic) == MODEL_INVALID) {
        return object;
    }
    compSearchStruct->m_pFrame = reinterpret_cast<RwFrame*>(atomic);
    return nullptr;
}

// 0x6D34D0
RpAtomic* RemoveAllUpgradesCB(RpAtomic* atomic, void* data) {
    const auto mi = CVisibilityPlugins::GetModelInfo(atomic);
    if (mi) {
        RpClumpRemoveAtomic(atomic->clump, atomic);
        RpAtomicDestroy(atomic);
        mi->RemoveRef();
    }
    return atomic;
}

// NOTSA, common code for CreateUpgradeAtomic, CreateReplacementAtomic and AddReplacementUpgrade
static void SetupUpgradeAtomicRendering(RpAtomic* atomic, bool setAlpha) {
    RpMaterial* hasAlphaMaterial = nullptr;
    RpGeometryForAllMaterials(RpAtomicGetGeometry(atomic), CVehicleModelInfo::HasAlphaMaterialCB, &hasAlphaMaterial);
    if (hasAlphaMaterial) {
        CVisibilityPlugins::SetAtomicRenderCallback(atomic, CVisibilityPlugins::RenderVehicleHiDetailAlphaCB);
        if (setAlpha) { // this branch is valid only for CVehicle::CreateUpgradeAtomic() call case
            CVisibilityPlugins::SetAtomicFlag(atomic, eAtomicComponentFlag::ATOMIC_ALPHA);
        }
    } else {
        CVisibilityPlugins::SetAtomicRenderCallback(atomic, CVisibilityPlugins::RenderVehicleHiDetailCB);
    }
    CVehicleModelInfo::SetRenderPipelinesCB(atomic, nullptr); // does nothing
}

// 0x6D3510
RpAtomic* CVehicle::CreateUpgradeAtomic(CBaseModelInfo* mi, const UpgradePosnDesc* upgradePosn, RwFrame* parentComponent, bool isDamaged) {
    if (isDamaged) {
        CDamageAtomicModelInfo::ms_bCreateDamagedVersion = true;
    }

    const auto atomic = reinterpret_cast<RpAtomic*>(mi->CreateInstance()); // Trust me, CreateInstace returns an atomic in this case
    const auto frame = RpAtomicGetFrame(atomic);
    const auto mat   = RwFrameGetMatrix(frame);

    // Update it's position
    upgradePosn->m_qRotation.Get(mat);
    RwV3dAssign(RwMatrixGetPos(mat), &upgradePosn->m_vPosition);
    RwMatrixUpdate(mat);

    // Update us and parent frame
    RpClumpAddAtomic(GetRpClump(), atomic);
    RwFrameAddChild(parentComponent, frame);

    mi->AddRef();

    CVisibilityPlugins::SetAtomicId(atomic, isDamaged ? eAtomicComponentFlag::ATOMIC_DAMAGED : eAtomicComponentFlag::ATOMIC_OK);
    CVisibilityPlugins::SetAtomicFlag(atomic, eAtomicComponentFlag::ATOMIC_UPGRADE);
    CVisibilityPlugins::SetAtomicFlag(atomic, eAtomicComponentFlag::ATOMIC_DONT_CULL);

    SetupUpgradeAtomicRendering(atomic, true); // 0x6D35C1 - 0x6D3608

    CDamageAtomicModelInfo::ms_bCreateDamagedVersion = false;
    return atomic;
}

// 0x6D3630
void CVehicle::RemoveUpgrade(int32 upgradeId) {
    RpClumpForAllAtomics(GetRpClump(), RemoveUpgradeCB, reinterpret_cast<void*>(upgradeId));
}

// 0x6D3650
int32 CVehicle::GetUpgrade(int32 upgradeId) {
    tCompSearchStructById data = { upgradeId, nullptr };
    RpClumpForAllAtomics(GetRpClump(), FindUpgradeCB, &data);
    if (data.m_pFrame) {
        return CVisibilityPlugins::GetModelInfoIndex(reinterpret_cast<RpAtomic*>(data.m_pFrame));
    }

    switch (upgradeId) {
    case UPGRADE_NITRO:
        if (handlingFlags.bNosInst) {
            return ModelIndices::MI_NITRO_BOTTLE_SMALL;
        }
        break;
    case UPGRADE_HYDRAULICS:
        if (handlingFlags.bHydraulicInst) {
            return ModelIndices::MI_HYDRAULICS;
        }
        break;
    case UPGRADE_STEREO:
        if (vehicleFlags.bUpgradedStereo) {
            return ModelIndices::MI_STEREO_UPGRADE;
        }
        break;
    }
    return MODEL_INVALID;
}

// 0x6D3700
RpAtomic* CVehicle::CreateReplacementAtomic(CBaseModelInfo* mi, RwFrame* parentFrame, eAtomicComponentFlag flags, bool isDamaged, bool bIsWheel) {
    if (isDamaged) {
        CDamageAtomicModelInfo::ms_bCreateDamagedVersion = true;
    }

    const auto atomic = reinterpret_cast<RpAtomic*>(mi->CreateInstance());
    const auto frame = RpAtomicGetFrame(atomic);

    mi->AddRef();

    // Update us and parent frame
    RpClumpAddAtomic(GetRpClump(), atomic);

    if (bIsWheel) {
        const auto mat = RwFrameGetMatrix(frame);
        CMatrix::GetIdentity().UpdateRwMatrix(mat);
        mat->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEMASK;
        CVisibilityPlugins::SetFrameHierarchyId(frame, 0);
        RwFrameAddChild(parentFrame, frame);
    } else {
        RpAtomicSetFrame(atomic, parentFrame);
        RwFrameDestroy(frame);
    }

    CVisibilityPlugins::SetAtomicId(atomic, flags & ~eAtomicComponentFlag::ATOMIC_MASK);
    CVisibilityPlugins::SetAtomicFlag(atomic, isDamaged ? eAtomicComponentFlag::ATOMIC_DAMAGED : eAtomicComponentFlag::ATOMIC_OK);

    SetupUpgradeAtomicRendering(atomic, false); // 0x6D37D9 - 0x6D380D

    CDamageAtomicModelInfo::ms_bCreateDamagedVersion = false;

    return atomic;
}

// 0x6D3830
void CVehicle::AddReplacementUpgrade(int32 upgradeModelIndex, int32 nodeId) {
    const auto frameOfUpgrade = CClumpModelInfo::GetFrameFromId(GetRpClump(), nodeId);
    auto       flags          = eAtomicComponentFlag::ATOMIC_NONE;
    RwFrameForAllObjects(frameOfUpgrade, RemoveObjectsCB, &flags);
    RwFrameForAllChildren(frameOfUpgrade, RemoveObjectsCB, &flags);

    const auto miUpgrade = CModelInfo::GetModelInfo(upgradeModelIndex);
    const auto atomic    = reinterpret_cast<RpAtomic*>(miUpgrade->CreateInstance());
    miUpgrade->AddRef();

    const auto frame = RpAtomicGetFrame(atomic);
    RpClumpAddAtomic(GetRpClump(), atomic);
    RpAtomicSetFrame(atomic, frameOfUpgrade);
    RwFrameDestroy(frame);

    CVisibilityPlugins::SetAtomicId(atomic, flags & ~eAtomicComponentFlag::ATOMIC_MASK);
    CVisibilityPlugins::SetAtomicFlag(atomic, eAtomicComponentFlag::ATOMIC_OK);

    SetupUpgradeAtomicRendering(atomic, false);  // 0x6D38D5 - 0x6D390B

    CDamageAtomicModelInfo::ms_bCreateDamagedVersion = false;

    if (nodeId == eCarNodes::CAR_EXHAUST) {
        if (m_pHandlingData->m_bDoubleExhaust) {
            auto replAtomic            = CreateReplacementAtomic(miUpgrade, frameOfUpgrade, flags, false, true);
            auto replAtomicModelling   = RwFrameGetMatrix(RpAtomicGetFrame(replAtomic));
            replAtomicModelling->pos.x = RwFrameGetMatrix(frameOfUpgrade)->pos.x * -2.0f;
            RwMatrixUpdate(replAtomicModelling);
        }
    } else if (nodeId == eCarNodes::CAR_BUMP_FRONT || nodeId == eCarNodes::CAR_BUMP_REAR) {
        const auto vehMI = GetModelInfo()->AsVehicleModelInfoPtr();
        CCustomCarPlateMgr::SetupClumpAfterVehicleUpgrade(GetRpClump(), vehMI->m_pPlateMaterial, vehMI->m_nPlateType);
    }

    if (miUpgrade->AsDamageAtomicModelInfoPtr()) {
        CreateReplacementAtomic(miUpgrade, frameOfUpgrade, flags, true, false);
        if (frameOfUpgrade) {
            RwFrameForAllObjects(frameOfUpgrade, SetVehicleAtomicVisibilityCB, reinterpret_cast<void*>(eAtomicComponentFlag::ATOMIC_OK));
            RwFrameForAllChildren(frameOfUpgrade, SetVehicleAtomicVisibilityCB, reinterpret_cast<void*>(eAtomicComponentFlag::ATOMIC_OK));
        }
    }
}

// 0x6D39E0
void CVehicle::RemoveReplacementUpgrade(int32 frameId) {
    auto frameOfUpgrade = CClumpModelInfo::GetFrameFromId(GetRpClump(), frameId);
    auto atomicFlags    = ATOMIC_NONE;
    RwFrameForAllObjects(frameOfUpgrade, RemoveObjectsCB, &atomicFlags);
    RwFrameForAllChildren(frameOfUpgrade, RemoveObjectsCB, &atomicFlags);

    CopyObjectsCB_TargetClump = GetRpClump();
    RwFrameForAllObjects(
        CClumpModelInfo::GetFrameFromId(GetModelInfo()->GetRpClump(), frameId),
        CopyObjectsCB,
        frameOfUpgrade
    );
}

// 0x6D3A50
int32 CVehicle::GetReplacementUpgrade(int32 nodeId) {
    const auto frame = CClumpModelInfo::GetFrameFromId(GetRpClump(), nodeId);
    tCompSearchStructById data = { nodeId, nullptr };
    RwFrameForAllObjects(frame, FindReplacementUpgradeCB, &data);
    if (data.m_pFrame) {
        return CVisibilityPlugins::GetModelInfoIndex(reinterpret_cast<RpAtomic*>(data.m_pFrame));
    } else {
        return MODEL_INVALID;
    }
}

// 0x6D3AB0
void CVehicle::RemoveAllUpgrades() {
    RpClumpForAllAtomics(GetRpClump(), RemoveAllUpgradesCB, nullptr);
    m_anUpgrades.fill(-1);
}

// 0x6D3AE0
int32 CVehicle::GetSpareHasslePosId() const {
    const auto numberOfPositions = [&] {
        switch (m_nVehicleSubType) {
        case eVehicleType::VEHICLE_TYPE_BIKE:
        case eVehicleType::VEHICLE_TYPE_BMX:
        case eVehicleType::VEHICLE_TYPE_QUAD:
            return 2;
        case eVehicleType::VEHICLE_TYPE_AUTOMOBILE:
            return 6;
        default:
            return 0;
        }
    }();

    for (auto i = 0; i < numberOfPositions; i++) {
        if ((m_nHasslePosId  & (1 << i)) == 0) {
            return i;
        }
    }

    return -1;
}

// 0x6D3B30
void CVehicle::SetHasslePosId(int32 hasslePos, bool enable) {
    if (enable) {
        m_nHasslePosId |= 1 << hasslePos;
    } else {
        m_nHasslePosId ^= 1 << hasslePos;
    }
}

// 0x6D3B60
void CVehicle::InitWinch(int32 winchType) {
    m_ropeType = winchType;
}

// 0x6D3B80
void CVehicle::UpdateWinch() {
    if (!m_ropeType) {
        return;
    }

    const auto ropeID = GetRopeID();

    const auto GetZAndSegmentCount = [&, this]() -> std::pair<float, uint32> {
        const auto baseLen = (eRopeType)m_ropeType == eRopeType::MAGNET ? -0.2f : -0.6f;
        if (const auto ropeIdx = CRopes::FindRope(ropeID); ropeIdx >= 0) { // Inverted condition
            const auto& rope = CRopes::GetRope(ropeIdx);
            const auto  segCount = (uint32)(rope.m_Height * 32.f);
            return { (rope.m_TotalLength * rope.m_Height) - ((float)segCount * rope.m_SegmentLength) + baseLen, segCount };
        }
        return { baseLen, 0 };
    };

    const auto [pointZ, segCount] = GetZAndSegmentCount();
    CRopes::RegisterRope(
        ropeID,
        m_ropeType,
        m_matrix->TransformPoint(CVector{ 0.f, 0.f, pointZ }),
        false,
        segCount,
        1u,
        this,
        20'000u
    );
}

// 0x6D3C70
void CVehicle::RemoveWinch() {
    // NOTE: This function is not correct, as in
    //       the original code uses `&this[29]` as the rope index (and not `GetRopeID()`).
    //       BUT it's not used anywhere, so..

    NOTSA_UNREACHABLE("Unused function");

    if (const auto ropeIdx = GetRopeID(); ropeIdx >= 0) {
        CRopes::GetRope(ropeIdx).Remove();
    }

    m_ropeType = 0;
}

CVector CVehicle::GetDriverSeatDummyPositionOS() const {
    return GetDummyPositionObjSpace(
        IsBoat() ? DUMMY_LIGHT_FRONT_MAIN : DUMMY_SEAT_FRONT
    );
}

CVector CVehicle::GetDriverSeatDummyPositionWS() {
    return GetMatrix().TransformPoint(GetDriverSeatDummyPositionOS());
}

CVehicleAnimGroup& CVehicle::GetAnimGroup() const {
    return CVehicleAnimGroupData::GetVehicleAnimGroup(m_pHandlingData->m_nAnimGroup);
}

AssocGroupId CVehicle::GetAnimGroupId() const {
    return m_pHandlingData->GetAnimGroupId();
}

// 0x6D3CB0
void CVehicle::ReleasePickedUpEntityWithWinch() const {
    return CRopes::GetRope(GetRopeID()).ReleasePickedUpObject();
}

// 0x6D3CD0
void CVehicle::PickUpEntityWithWinch(CEntity* entity) const {
    return CRopes::GetRope(GetRopeID()).PickUpObject(entity);
}

// 0x6D3CF0
CEntity* CVehicle::QueryPickedUpEntityWithWinch() const {
    return CRopes::GetRope(GetRopeID()).m_CarriedEntity;
}

// 0x6D3D10
float CVehicle::GetRopeHeightForHeli() const {
    return CRopes::GetRope(GetRopeID()).m_Height;
}

// 0x6D3D30
void CVehicle::SetRopeHeightForHeli(float height) const {
    CRopes::GetRope(GetRopeID()).m_Height = height;
}

// 0x6D3D60
void CVehicle::RenderDriverAndPassengers() {
    if (m_pDriver && m_pDriver->m_nPedState == PEDSTATE_DRIVING) {
        m_pDriver->Render();
    }

    for (auto& passenger : m_apPassengers) {
        if (passenger && passenger->m_nPedState == PEDSTATE_DRIVING) {
            passenger->Render();
        }
    }
}

// 0x6D3DB0
void CVehicle::PreRenderDriverAndPassengers() {
    if (m_pDriver && m_pDriver->m_nPedState == PEDSTATE_DRIVING) {
        m_pDriver->PreRenderAfterTest();
    }

    for (auto& passenger : m_apPassengers) {
        if (passenger && passenger->m_nPedState == PEDSTATE_DRIVING) {
            passenger->PreRenderAfterTest();
        }
    }
}

// 0x6D3E00
float CVehicle::GetPlaneGunsAutoAimAngle() {
    switch (m_nModelIndex) {
    case MODEL_SEASPAR:  return 10.0f;
    case MODEL_RUSTLER:
    case MODEL_MAVERICK:
    case MODEL_POLMAV:
    case MODEL_HYDRA:
    case MODEL_CARGOBOB:
    case MODEL_TORNADO:  return 15.0f;
    case MODEL_RCTIGER:  return 20.0f;
    case MODEL_HUNTER:   return 25.0f;
    case MODEL_RCBARON:  return 30.0f;
    default:
        return 0.0f;
    }
}

// 0x6D3F30
int32 CVehicle::GetPlaneNumGuns() {
    switch (m_nModelIndex) {
    case MODEL_HUNTER:
    case MODEL_SEASPAR:
    case MODEL_RCBARON:
    case MODEL_MAVERICK:
    case MODEL_POLMAV:
    case MODEL_CARGOBOB:
        return 1;
    case MODEL_RUSTLER:
        return 6;
    case MODEL_HYDRA:
    case MODEL_TORNADO:
        return 2;
    default:
        return 0;
    }
}

// 0x6D4010
void CVehicle::SetFiringRateMultiplier(float multiplier) {
    multiplier = std::clamp(multiplier, 0.0f, 15.9375f);
    switch (m_nVehicleSubType) {
    case VEHICLE_TYPE_PLANE:
        AsPlane()->m_nFiringMultiplier = uint8(multiplier * 16.0f);
        break;
    case VEHICLE_TYPE_HELI:
        AsHeli()->m_nFiringMultiplier = uint8(multiplier * 16.0f);
        break;
    }
}

// 0x6D4090
float CVehicle::GetFiringRateMultiplier() {
    switch (m_nVehicleSubType) {
    case VEHICLE_TYPE_PLANE:
        return float(AsPlane()->m_nFiringMultiplier) / 16.0f;
    case VEHICLE_TYPE_HELI:
        return float(AsHeli()->m_nFiringMultiplier) / 16.0f;
    default:
        return 1.0f;
    }
}

// 0x6D40E0
uint32 CVehicle::GetPlaneGunsRateOfFire() {
    const auto mult = GetFiringRateMultiplier();
    switch (m_nModelIndex) {
    case MODEL_SEASPAR:
    case MODEL_RCBARON:
        return uint32(40.0f / mult);
    case MODEL_RUSTLER:
        return uint32(80.0f / mult);
    case MODEL_HYDRA:
        return uint32(17.0f / mult);
    case MODEL_CARGOBOB:
        return uint32(100.0f / mult);
    case MODEL_TORNADO:
        return uint32(45.0f / mult);
    default:
        return uint32(60.0f / mult);
    }
}

// 0x6D4290
CVector CVehicle::GetPlaneGunsPosition(int32 gunId) {
    const auto pos = GetModelInfo()->AsVehicleModelInfoPtr()->GetModelDummyPosition(DUMMY_VEHICLE_GUN);
    if (!pos.IsZero()) {
        return pos;
    }

    switch (m_nModelIndex) {
    case MODEL_HUNTER:   return VehicleGunOffset[0];
    case MODEL_SEASPAR:  return { -0.5f, 2.4f, -0.785f }; // 0x8D35F8
    case MODEL_RCBARON:  return { 0.0f, 0.45f, 0.0f };    // 0x8D3634
    case MODEL_RUSTLER:  return CVector{ 2.19f, 1.5f, -0.58f } + CVector{ 0.2f, 0.0f, 0.0f } * (float)(gunId - 1);  // 0x8D3610 (posn), 0x8D361C (offset)
    case MODEL_MAVERICK: return { 0.0f, 2.85f, -0.5f };   // 0x8D35E0
    case MODEL_POLMAV:   return { 0.0f, 2.85f, -0.5f };   // 0x8D35EC [Values same as the maverick's]
    case MODEL_HYDRA:    return { 1.48f, 0.44f, -0.52f }; // 0x8D3628
    case MODEL_CARGOBOB: return { 0.0f, 6.87f, -1.65f };  // 0x8D3604
    case MODEL_TORNADO:  return {};                       // 0xC1CC2C
    default:
        return { 0.f, 0.f, 0.f };
    }
}

// 0x6D4590
uint32 CVehicle::GetPlaneOrdnanceRateOfFire(eOrdnanceType type) {
    const auto mult = GetFiringRateMultiplier();
    switch (m_nModelIndex) {
    case MODEL_HUNTER:
        return (uint32)((float)500 / mult);
    case MODEL_SEASPAR:
    case MODEL_RUSTLER:
        return (uint32)((float)1000 / mult);
    case MODEL_HYDRA:
        return (uint32)((float)(type != ORDNANCE_TYPE_PRIMARY ? 1'000 : 500) / mult); // todo: heat trap / missile?
    default:
        return (uint32)((float)350 / mult);
    }
}

// 0x6D46E0
CVector CVehicle::GetPlaneOrdnancePosition(eOrdnanceType type) {
    // CVector result;
    // ((void(__thiscall*)(CVehicle*, CVector*, eOrdnanceType))0x6D46E0)(this, &result, type);
    // return result;

    const auto pos = GetVehicleModelInfo()->GetModelDummyPosition(DUMMY_VEHICLE_GUN);
    if (!pos.IsZero()) {
        return pos;
    }

    constexpr CVector HUNTER_ORDNANCE_POS  = { 2.17f, 1.00f, -0.80f }; // 0x8D3640
    constexpr CVector RUSTLER_ORDNANCE_POS = { 2.19f, 1.50f, -0.58f }; // 0x8D364C
    constexpr CVector HYDRA_1_ORDNANCE_POS = { 3.70f, 0.98f, -1.02f }; // 0x8D3658
    constexpr CVector HYDRA_2_ORDNANCE_POS = { 3.92f, 0.98f, -1.02f }; // 0x8D3664

    constexpr CVector SEASPAR_ORDNANCE_POS = { }; // 0xC1CC38;
    constexpr CVector RCBARON_ORDNANCE_POS = { }; // 0xC1CC50;
    constexpr CVector TORNADO_ORDNANCE_POS = { }; // 0xC1CC44;

    switch (m_nModelIndex) {
    case MODEL_HUNTER:  return HUNTER_ORDNANCE_POS;
    case MODEL_SEASPAR: return SEASPAR_ORDNANCE_POS;
    case MODEL_RCBARON: return RCBARON_ORDNANCE_POS;
    case MODEL_RUSTLER: return RUSTLER_ORDNANCE_POS;
    case MODEL_HYDRA:
        if (type == ORDNANCE_TYPE_PRIMARY) {
            return HYDRA_1_ORDNANCE_POS;
        } else if (type == ORDNANCE_TYPE_SECONDARY) {
            return HYDRA_2_ORDNANCE_POS;
        }
        return pos;
    case MODEL_TORNADO: return TORNADO_ORDNANCE_POS;
    default:
        return {};
    }
}

// 0x6D4900
void CVehicle::SelectPlaneWeapon(bool isFiring, eOrdnanceType type) {
    const auto GetWeaponToUse = [&, this] {
        switch (m_nModelIndex) {
        case MODEL_TORNADO: // Originally a separate case at the bottom, but since they both do the same, I moved it here.
        case MODEL_HUNTER:
            if (type == ORDNANCE_TYPE_PRIMARY) {
                return CAR_WEAPON_DOUBLE_ROCKET;
            } else {
                return isFiring ? CAR_WEAPON_HEAVY_GUN : m_nVehicleWeaponInUse;
            }
        case MODEL_SEASPAR:
        case MODEL_RCBARON:
            return isFiring ? CAR_WEAPON_HEAVY_GUN : m_nVehicleWeaponInUse;

        case MODEL_RUSTLER:
            if (type == ORDNANCE_TYPE_PRIMARY) {
                return CAR_WEAPON_FREEFALL_BOMB;
            } else {
                return isFiring ? CAR_WEAPON_HEAVY_GUN : m_nVehicleWeaponInUse;
            }
        case MODEL_HYDRA: {
            switch (type) {
            case ORDNANCE_TYPE_PRIMARY:
                return CAR_WEAPON_DOUBLE_ROCKET;
            case ORDNANCE_TYPE_SECONDARY:
                return CAR_WEAPON_LOCK_ON_ROCKET;
            default:
                return isFiring ? CAR_WEAPON_HEAVY_GUN : m_nVehicleWeaponInUse;
            }
        }
        default:
            return m_nVehicleWeaponInUse;
        }
    };
    m_nVehicleWeaponInUse = GetWeaponToUse();
}

// 0x6D4AD0
void CVehicle::DoPlaneGunFireFX(CWeapon* weapon, CVector& particlePos, CVector& gunshellPos, int32 fxIdx) {
    const auto DoFx = [&](auto& parts) {
        if (!parts) {
            const auto nguns = GetPlaneNumGuns();
            parts = new FxSystem_c*[nguns];
            rng::fill(std::span{ parts, (size_t)nguns }, nullptr);
        }

        if (parts) {
            auto& part = parts[fxIdx];
            if (!part) {
                part = g_fxMan.CreateFxSystem(
                    "gunflash",
                    CVector{0.f, 0.f, 0.f},
                    RwFrameGetMatrix(RpClumpGetFrame(GetRpClump())),
                    false
                );
            }
            if (part) {
                part->SetOffsetPos(particlePos);
                part->Play();
            }
        }

        if (s_bPlaneGunsEjectShellCasings) {
            weapon->AddGunshell(this, gunshellPos, { 0.f, 0.1f }, 0.5f);
        }

        CPointLights::AddLight(0, gunshellPos, { 0.f, 0.f, 0.f }, 3.f, 0.5f, 0.4f, 0.f);
    };


    switch (m_nVehicleSubType) {
    case VEHICLE_TYPE_PLANE: {
        DoFx(AsPlane()->m_pGunParticles);
        break;
    }
    case VEHICLE_TYPE_HELI: {
        DoFx(AsHeli()->m_ppGunflashFx);
        break;
    }
    default: {
        return;
    }
    }
}

// 0x6D4D30
void CVehicle::FirePlaneGuns() {
    if (!GetPlaneNumGuns()) {
        return;
    }

    if (CTimer::GetTimeInMS() <= m_nGunFiringTime + GetPlaneGunsRateOfFire()) {
        return;
    }

    struct ModelGunInfo {
        bool        isDoubleGun{};
        uint8       freq{};
        eWeaponType weap{};
    };
    const auto GetModelGunInfo = [this]() -> std::optional<ModelGunInfo> {
        switch (m_nModelIndex) {
        case MODEL_HUNTER:
        case MODEL_CARGOBOB:
            return ModelGunInfo{ false, 160u, WEAPON_MINIGUN };
        case MODEL_SEASPAR:
        case MODEL_RCBARON:
        case MODEL_MAVERICK:
        case MODEL_POLMAV:
            return ModelGunInfo{ false, 92u, WEAPON_M4 };
        case MODEL_RUSTLER: {
            if (m_nGunsCycleIndex + 1 == 3) {
                m_nGunsCycleIndex = 0;
            } else {
                m_nGunsCycleIndex++;
            }
            return ModelGunInfo{ true, 225u, WEAPON_M4 };
        }
        case MODEL_HYDRA:
        case MODEL_TORNADO:
            return ModelGunInfo{ true, 123u, WEAPON_MINIGUN };
        default:
            return std::nullopt;
        }
    };

    const auto ginfo = GetModelGunInfo();
    if (!ginfo.has_value()) {
        return;
    }

    const auto [giIsDoubleGun, giFreq, giWeaponType] = *ginfo;

    CWeapon weapon{ giWeaponType, 5000 };

          auto planeGunPosMS  = GetPlaneGunsPosition(m_nGunsCycleIndex); // MS = Model Space
    const auto velocityOffset = m_vecMoveSpeed * CTimer::GetTimeStep();
          auto gunShellPos    = velocityOffset +  m_matrix->TransformPoint(planeGunPosMS);

    const auto FireGun = [&](const auto gunId) {
        DoPlaneGunFireFX(
            &weapon,
            planeGunPosMS,
            gunShellPos,
            gunId
        );
        weapon.FireInstantHit(this, &gunShellPos, &gunShellPos);
    };

    if (giIsDoubleGun) {
        // NOTE: There might be a bug in the original code, being that
        //       the gun position (`planeGunPosMS`) is not recalculated for the second gun
        //       although, the gunId in `GetPlaneGunsPosition` is only used for the "rustler"
        for (auto i = 0u; i < 2; i++) {
            FireGun(m_nGunsCycleIndex * 2 + i);
        }
    } else {
        FireGun(m_nGunsCycleIndex);
    }

    // Shake pad (if necessary)
    const auto GetPadIdToShake = [this]() -> std::optional<int32> {
        if (GetStatus() == STATUS_REMOTE_CONTROLLED) {
            return 0;
        }

        if (m_pDriver && m_pDriver->IsPlayer()) {
            return m_pDriver->GetPadNumber();
        }

        return std::nullopt;
    };
    if (const auto padId = GetPadIdToShake()) {
        CPad::GetPad(*padId)->StartShake(240, giFreq, 0);
    }

    AudioEngine.ReportWeaponEvent(AE_WEAPON_FIRE_PLANE, giWeaponType == WEAPON_MINIGUN ? WEAPON_M4 : giWeaponType, this); // Unsure about why the change the M4 => minigun but okay

    m_nGunFiringTime = CTimer::GetTimeInMS();
}

// 0x6D5110
void CVehicle::FireUnguidedMissile(eOrdnanceType type, bool useRateLimit) {
    FireMissleTypeImpl(nullptr, CAR_WEAPON_DOUBLE_ROCKET, type, useRateLimit);
}

// 0x6D5400
bool CVehicle::CanBeDriven() const {
    if (IsSubTrailer() || IsSubTrain() && AsTrain()->m_nTrackId || vehicleFlags.bIsRCVehicle) {
        return false;
    }
    return GetDriverSeatDummyPositionOS().SquaredMagnitude() > 0.0f;
}

// 0x6D5490
void CVehicle::ReactToVehicleDamage(CPed* dmgCauser) {
    const auto DoReact = [=](CPed* pedThatLooks, CEntity* pedToLookAt) {
        g_ikChainMan.LookAt("ReactToVhclDam", pedThatLooks, pedToLookAt, CGeneral::GetRandomNumberInRange(2000, 5000), BONE_HEAD, nullptr, false, 0.25f, 500, 3, false);
    };

    const auto& passenger = m_apPassengers[0];

    if (m_pDriver) {
        if (passenger) {
            DoReact(m_pDriver, CGeneral::DoCoinFlip() ? dmgCauser : passenger);
        } else {
            DoReact(m_pDriver, dmgCauser);
        }
    }

    if (passenger) {
        DoReact(passenger, CGeneral::DoCoinFlip() ? dmgCauser : m_pDriver);
    }
}

// 0x6D55C0
bool CVehicle::GetVehicleLightsStatus() {
    // I've changed the logic flow a little bit so avoid the usage of variables
    // 0x6D566A - This branch overwrites everything, so test it first
    if (   m_pDriver
        && IsPedTypeGang(m_pDriver->m_nPedType)
        && m_pDriver->m_nRandomSeed % 2
        && CPopCycle::m_bCurrentZoneIsGangArea
    ) {
        return false; // Real OG' don't use lights! Vo�l�!
    }

    // The rest pretty much follows the original code

    if (CClock::GetIsTimeInRange(21, 6)) {
        return true;
    }

    if (CClock::GetGameClockHours() == 20 && CClock::GetGameClockMinutes() > (m_nRandomSeed % 64)) {
        return true;
    }
    if (CClock::GetGameClockHours() == 6 && CClock::GetGameClockMinutes() < (m_nRandomSeed % 64)) {
        return true;
    }

    if (const auto treshold = (float)m_nRandomSeed / 50'000.f; CWeather::Foggyness > treshold || CWeather::WetRoads > treshold) {
        return true;
    }

    return m_fContactSurfaceBrightness < 0.05f && CCullZones::CamNoRain();
}

// 0x6D5CF0
bool CVehicle::CanPedLeanOut(CPed* ped) {
    switch (m_pHandlingData->m_nAnimGroup) {
    case ANIM_GROUP_COLT45:
        return notsa::contains(std::array{ m_pDriver, m_apPassengers[0] }, ped);
    case ANIM_GROUP_COLT_COP:
    case ANIM_GROUP_COLT45PRO:
    case ANIM_GROUP_SAWNOFF:
    case ANIM_GROUP_SAWNOFFPRO:
    case ANIM_GROUP_SILENCED:
        return false;
    default: {
        switch (m_nVehicleSubType) {
        case VEHICLE_TYPE_HELI:
        case VEHICLE_TYPE_PLANE:
        case VEHICLE_TYPE_TRAIN:
        case VEHICLE_TYPE_BOAT:
            return false;
        default:
            return true;
        }
    }
    }
}

// 0x6D5D70
void CVehicle::SetVehicleCreatedBy(eVehicleCreatedBy createdBy) {
    if (GetCreatedBy() != createdBy) {
        CCarCtrl::UpdateCarCount(this, true);
        m_nCreatedBy = createdBy;
        CCarCtrl::UpdateCarCount(this, false);
    }
}

// unknown
float CVehicle::GetNewSteeringAmt() {
    return 0.0f;
}

// 0x6D64F0
void CVehicle::SetupRender() {
    const auto mi = GetModelInfo()->AsVehicleModelInfoPtr();

    RwRenderStateSet(rwRENDERSTATECULLMODE, RWRSTATE(TRUE));

    if (IsAutomobile()) {
        AsAutomobile()->CustomCarPlate_BeforeRenderingStart(*mi);
    }

    // Handle remap TXD
    if (m_nRemapTxd < 0) {
        vehicleFlags.bDontSetColourWhenRemapping = false;
    } else {
        // Make sure it's loaded, if not, request it to be loaded
        if (CStreaming::IsModelLoaded(TXDToModelId(m_nRemapTxd))) {
            // If there was a remap texture set, remove it
            if (m_pRemapTexture) {
                m_pRemapTexture = nullptr;
                CTxdStore::RemoveRef(m_nPreviousRemapTxd);
            }

            // Add ref to current txd
            CTxdStore::AddRef(m_nRemapTxd);

            m_nPreviousRemapTxd = m_nRemapTxd;

            // Set this to -1. From the looks of it, this
            // should be set during the frame or something
            // and then it's loaded here
            // instead of having to load the txd and all that mid-frame
            m_nRemapTxd = -1;

            // Store texture of current txd
            m_pRemapTexture = GetFirstTexture(CTxdStore::GetTxd(m_nPreviousRemapTxd));

            if (!vehicleFlags.bDontSetColourWhenRemapping) {
                m_nPrimaryColor = 1;
            }
        } else {
            CStreaming::RequestModel(TXDToModelId(m_nRemapTxd), STREAMING_KEEP_IN_MEMORY);
        }
    }

    mi->SetVehicleColour(
        m_nPrimaryColor,
        m_nSecondaryColor,
        m_nTertiaryColor,
        m_nQuaternaryColor
    );

    CVehicleModelInfo::SetupLightFlags(this);
    CVehicleModelInfo::ms_pRemapTexture = m_pRemapTexture;
    CVehicleModelInfo::SetEditableMaterials(GetRpClump());
}

// 0x6D6C00
void CVehicle::ProcessWheel(CVector& wheelFwd,
                            CVector& wheelRight,
                            CVector& wheelContactSpeed,
                            CVector& wheelContactPoint,
                            int32 wheelsOnGround,
                            float thrust,
                            float brake,
                            float adhesion,
                            int8 wheelId,
                            float& wheelSpeed_unused,
                            tWheelState& outWheelState,
                            uint16 wheelStatus)
{
    // FIX_BUGS: remove inappropriate statics and fix alreadySkidding not reset
    bool braking         = false;
    bool driving         = false;
    bool alreadySkidding = notsa::bugfixes::CVehicle_ProcessWheel_and_ProcessBikeWheel_AlreadySkiddingNotReset ? false : true;

    float       right = 0.0f, fwd = 0.0f;
    const float contactSpeedFwd   = wheelFwd.Dot(wheelContactSpeed);
    const float contactSpeedRight = wheelRight.Dot(wheelContactSpeed);

    braking = brake != 0.0f;
    driving = !braking;
    if (driving && thrust == 0.0f) {
        driving = false;
    }

    adhesion *= CTimer::GetTimeStep();
    if (outWheelState != WHEEL_STATE_NORMAL) {
        alreadySkidding = true;
        adhesion *= m_pHandlingData->m_fTractionLoss;
        if (outWheelState == WHEEL_STATE_SPINNING) {
            if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_REMOTE_CONTROLLED) {
                adhesion *= (1.0f - std::abs(m_GasPedal) * WS_ALREADY_SPINNING_LOSS);
            }
        }
    }

    outWheelState = WHEEL_STATE_NORMAL;

    if (contactSpeedRight != 0.0f) {
        right = -(contactSpeedRight / wheelsOnGround);
        if (wheelStatus == WHEEL_STATUS_BURST) {
            right += std::min(contactSpeedFwd, fBurstSpeedMax) * CGeneral::GetRandomNumberInRange(-fBurstTyreMod, fBurstTyreMod);
        }
    }

    if (driving) {
        fwd   = thrust;
        right = std::clamp(right, -adhesion, adhesion);
    } else if (contactSpeedFwd != 0.0f) {
        fwd = -(contactSpeedFwd / wheelsOnGround);
        if (!braking && std::abs(m_GasPedal) < 0.01f) {
            if (IsBike()) {
                brake = gHandlingDataMgr.fWheelFriction * 0.6f / (m_pHandlingData->m_fMass + 200.0f);
            } else if (IsSubPlane()) {
                brake = 0.0f;
            } else {
                brake = gHandlingDataMgr.fWheelFriction / m_pHandlingData->m_fMass;

                if (m_pHandlingData->m_fMass < 500.0f) {
                    brake *= 0.1f;
                } else if (m_nModelIndex == MODEL_RCBANDIT) {
                    brake *= 0.2f;
                }
            }
        }
        if (brake > adhesion) {
            if (std::abs(contactSpeedFwd) > 0.005f) {
                outWheelState = WHEEL_STATE_FIXED;
            }
        } else {
            fwd = std::clamp(fwd, -brake, brake);
        }
    }

    const float slipSq = sq(right) + sq(fwd);
    if (slipSq > sq(adhesion)) {
        if (outWheelState != WHEEL_STATE_FIXED) {
            const float tractionLimit = (contactSpeedFwd > 0.15f && (!wheelId || wheelId == CAR_WHEEL_FRONT_RIGHT))
                ? 2.0f * WS_TRAC_FRAC_LIMIT
                : WS_TRAC_FRAC_LIMIT;
            outWheelState = (driving && tractionLimit * adhesion < std::abs(fwd))
                ? WHEEL_STATE_SPINNING
                : WHEEL_STATE_SKIDDING;
        }
        float trLoss = 1.0f;
        if (!alreadySkidding && outWheelState == WHEEL_STATE_SPINNING) {
            if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_REMOTE_CONTROLLED) {
                trLoss = m_pHandlingData->m_fTractionLoss * (1.0f - std::abs(m_GasPedal) * WS_ALREADY_SPINNING_LOSS);
            }
        }
        trLoss *= adhesion / std::sqrt(slipSq);
        fwd *= trLoss;
        right *= trLoss;
    }

    if (fwd != 0.0f || right != 0.0f) {
        CVector moveVec = fwd * wheelFwd + right * wheelRight;
        CVector turnVec = moveVec;

        const bool separateTurnForce = m_pHandlingData->m_fSuspensionAntiDiveMultiplier > 0.0f && (braking || driving);
        if (separateTurnForce) {
            turnVec -= (braking ? 1.0f : 0.5f) * (m_pHandlingData->m_fSuspensionAntiDiveMultiplier * wheelFwd * fwd);
        }

        const float speed     = moveVec.NormaliseAndMag(); // get speed and leave only dir component
        const float turnSpeed = separateTurnForce ? turnVec.NormaliseAndMag() : speed;
        if (!separateTurnForce) {
            turnVec = moveVec; // only dir component
        }

        CPhysical::ApplyMoveForce(moveVec * m_fMass * speed);
        CPhysical::ApplyTurnForce(turnVec * CPhysical::GetMass(wheelContactPoint, turnVec) * turnSpeed, wheelContactPoint);
    }
}

// 0x6D73B0
void CVehicle::ProcessBikeWheel(CVector& wheelFwd,
                                CVector& wheelRight,
                                CVector& wheelContactSpeed,
                                CVector& wheelContactPoint,
                                int32 wheelsOnGround,
                                float thrust,
                                float brake,
                                float adhesion,
                                float destabTraction,
                                int8 wheelId,
                                float& wheelSpeed_unused,
                                tWheelState& outWheelState,
                                eBikeWheelSpecial special,
                                uint16 wheelStatus)
{
    // see top of ProcessWheel
    bool braking         = false;
    bool driving         = false;
    bool reversing       = false;
    bool alreadySkidding = notsa::bugfixes::CVehicle_ProcessWheel_and_ProcessBikeWheel_AlreadySkiddingNotReset ? false : true;

    float       right = 0.0f, fwd = 0.0f;
    const float contactSpeedFwd = wheelFwd.Dot(wheelContactSpeed);

    braking   = brake != 0.0f;
    driving   = !braking && thrust != 0.0f;
    reversing = !braking && thrust < 0.0f;

    if (outWheelState != WHEEL_STATE_NORMAL) {
        alreadySkidding = true;
    }
    outWheelState = WHEEL_STATE_NORMAL;
    adhesion *= CTimer::GetTimeStep();
    // if moved to branch above and skidding bugfix is off, adhesion won't be always multiplied by trloss regardless of wheelstate
    // in that case og bug is not buggy enough, hence we have a doublefix
    if (alreadySkidding) {
        adhesion *= m_pHandlingData->m_fTractionLoss;
    }

    if (special != BIKE_WHEEL_F_SLIP && special != BIKE_WHEEL_R_SLIP) {
        const float contactSpeedRight = wheelRight.Dot(wheelContactSpeed);
        if (contactSpeedRight != 0.0f) {
            right = -(contactSpeedRight / wheelsOnGround);
            if (wheelStatus == WHEEL_STATUS_BURST) {
                right += std::min(contactSpeedFwd, fBurstBikeSpeedMax) * CGeneral::GetRandomNumberInRange(-fBurstBikeTyreMod, fBurstBikeTyreMod);
            }
        }
    }

    if (driving) {
        fwd   = thrust;
        right = std::clamp(right, -adhesion, adhesion);
    } else if (contactSpeedFwd != 0.0f) {
        fwd = -(contactSpeedFwd / wheelsOnGround);
        if (!braking && std::abs(m_GasPedal) < 0.01f) { // fpu 0x6D7630
            if (IsSubBMX()) {
                if (fwd > -0.05f && fwd < 0.05f) {
                    brake = 0.5f * gHandlingDataMgr.fWheelFriction / (m_pHandlingData->m_fMass + 200.0f);
                }
            } else if (IsBike()) {
                brake = 0.6f * gHandlingDataMgr.fWheelFriction / (m_pHandlingData->m_fMass + 200.0f);
            } else {
                brake = gHandlingDataMgr.fWheelFriction / m_pHandlingData->m_fMass;
                if (m_pHandlingData->m_fMass < 500.0f || GetModelIndex() == MODEL_RCBANDIT) { // fpu 0x6D76D8
                    brake *= 0.2f;
                }
            }
        }
        if (brake > adhesion) {
            if (std::abs(contactSpeedFwd) > 0.005f) {
                outWheelState = WHEEL_STATE_FIXED;
            }
        } else {
            fwd = std::clamp(fwd, -brake, brake);
        }
    }

    const float slipSq = sq(right) + sq(fwd);
    const float adhesionSq = sq(adhesion); // scalar
    if (slipSq <= adhesionSq) {
        if (destabTraction < 1.0f) {
            if (!alreadySkidding) {
                destabTraction *= m_pHandlingData->m_fTractionLoss;
            }
            if (adhesionSq * sq(destabTraction) < slipSq) {
                right *= (adhesion * destabTraction / std::sqrt(slipSq));
            }
        }
    } else {
        if (outWheelState != WHEEL_STATE_FIXED) {
            outWheelState = (driving && contactSpeedFwd < 0.1f)
                ? WHEEL_STATE_SPINNING
                : WHEEL_STATE_SKIDDING;
        }
        const float trLoss = adhesion * (alreadySkidding ? 1.0f : m_pHandlingData->m_fTractionLoss) / std::sqrt(slipSq);
        fwd *= trLoss;
        right *= trLoss;
        if (destabTraction < 1.0f) {
            right *= destabTraction;
        }
    }

    if (fwd != 0.0f || right != 0.0f) {
        CVector       moveVec          = right * wheelRight + fwd * wheelFwd;
        const float   speed            = moveVec.NormaliseAndMag(); // now get speed and leave only dir component
        const CVector turnImpulse      = moveVec * CPhysical::GetMass(wheelContactPoint, moveVec) * speed;
        const CVector turnImpulseRight = turnImpulse.Dot(GetRight()) * GetRight();

        CPhysical::ApplyMoveForce(moveVec * m_fMass * speed);

        if (wheelId != CAR_WHEEL_REAR_LEFT || !braking && !reversing) {
            CPhysical::ApplyTurnForce((turnImpulse - turnImpulseRight) * fTweakBikeWheelTurnForce, wheelContactPoint - wheelContactPoint.Dot(GetRight()) * GetRight());
        }
        CPhysical::ApplyTurnForce(turnImpulseRight, wheelContactPoint.Dot(GetForward()) * GetForward());
    }
}

// 0x6D7BC0
auto CVehicle::FindTyreNearestPoint(CVector2D point) -> eNearestCarWheel {
    const auto relativePt = point - GetPosition2D();
    const bool isFront = relativePt.Dot(GetForward()) > 0.f;
    if (IsBike()) { // only distinguishes front vs rear
        return isFront ? eNearestCarWheel::FRONT_LEFT : eNearestCarWheel::REAR_LEFT;
    }
    const bool isRight = relativePt.Dot(GetRight()) > 0.f;
    return isFront
        ? isRight ? eNearestCarWheel::FRONT_RIGHT : eNearestCarWheel::FRONT_LEFT
        : isRight ? eNearestCarWheel::REAR_RIGHT : eNearestCarWheel::REAR_LEFT;
}

// 0x6D7C90
void CVehicle::InflictDamage(CEntity* damager, eWeaponType weapon, float intensity, CVector coords) {
    bool damageable = false;
    if (!CanVehicleBeDamaged(damager, weapon, damageable)) {
        return;
    }

    if (GetStatus() == STATUS_PLAYER && CStats::GetPercentageProgress() >= 100.f) {
        intensity *= 0.5f;
    }

    if (intensity > 10.f && (damager == FindPlayerPed() || damager == FindPlayerVehicle()) && GetStatus() != STATUS_WRECKED) {
        FindPlayerInfo().m_nHavocCaused += 2u;
        FindPlayerInfo().m_fCurrentChaseValue += 1.0f;
        CStats::IncrementStat(STAT_COST_OF_PROPERTY_DAMAGED, CGeneral::GetRandomNumberInRange<float>(5, 25));
    }
    // Player check from 0x6D7DE7 moved here, this code is for NPC anyway
    if (damager && damager->GetIsTypePed() && !damager->AsPed()->IsPlayer() && (IsAutomobile() || IsBike())) {
        const auto isPedOnBike         = damager->AsPed()->m_pVehicle && damager->AsPed()->m_pVehicle->IsSubBike();
        const auto BurstTyreWithChance = [&](int32 baseChance) {
            const auto chance = isPedOnBike
                ? std::min(1, baseChance) // hard to hit on bike
                : baseChance;
            // changed != 0 to > 0, there is no point of it being negative
            if (chance > 0 && !vehicleFlags.bTyresDontBurst && (CGeneral::GetRandomNumber() & 0x7F) < chance) {
                if (IsBike() || GetVehicleAppearance() == VEHICLE_APPEARANCE_AUTOMOBILE) {
                    BurstTyre(CarWheelToCarPiece((eCarWheel)FindTyreNearestPoint(coords)), !IsBike());
                }
            }
        };
        if (isPedOnBike || !(GetModelIndex() == MODEL_COPBIKE && m_pDriver && m_pDriver->IsCop())) {
            if (IsBike() || GetVehicleAppearance() == VEHICLE_APPEARANCE_AUTOMOBILE) {
                switch (weapon) {
                case WEAPON_PISTOL:
                case WEAPON_PISTOL_SILENCED:
                case WEAPON_SHOTGUN:
                case WEAPON_MICRO_UZI:
                case WEAPON_MP5:
                case WEAPON_TEC9:
                case WEAPON_UZI_DRIVEBY:
                    BurstTyreWithChance(5);
                    break;
                case WEAPON_DESERT_EAGLE:
                    BurstTyreWithChance(64); // only for masters!
                    break;
                case WEAPON_AK47:
                case WEAPON_M4:
                    BurstTyreWithChance(10);
                    break;
                }
            }
        }
    }

    if (damageable && vehicleFlags.bPetrolTankIsWeakPoint) {
        // only player allowed to do a fatal hit
        if (damager && damager->GetIsTypePed() && damager->AsPed()->IsPlayer()) {
            const CVector& gasCapPos = GetVehicleModelInfo()->GetModelDummyPosition(DUMMY_GAS_CAP);
            if (!gasCapPos.IsZero()) {
                if ((coords - GetMatrix() * gasCapPos).Magnitude() < 0.25f) {
                    intensity = std::min(m_fHealth, 1100.0f);
                }
            }
        }
    }

    if ((IsSubHeli() || IsSubPlane()) && !vehicleFlags.bIsRCVehicle) {
        switch (weapon) {
        case WEAPON_EXPLOSION:
        case WEAPON_GRENADE:
        case WEAPON_ROCKET:
        case WEAPON_ROCKET_HS:
            break;
        default:
            intensity *= 0.4f;
        }
    }

    const auto AddVehicleDamageWeaponEventResponse = [&](CPed*& pedToResponse) {
        if (pedToResponse) {
            pedToResponse->GetEventGroup().Add(CEventVehicleDamageWeapon{ this, damager, weapon });
        }
    };

    if (m_fHealth > 0.0f) {
        m_nLastWeaponDamageType = weapon;
        if (damager) {
            m_pLastDamageEntity = damager;
            damager->RegisterReference(&m_pLastDamageEntity);
        }
        if (m_fHealth <= intensity) {
            m_fHealth = 0.0f;
            if (damager == FindPlayerPed()) {
                if (IsSubHeli() && !vehicleFlags.bIsRCVehicle) {
                    CCrime::ReportCrime(eCrimeType::CRIME_DESTROY_HELI, this, damager->AsPed());
                } else if (IsSubPlane() && !vehicleFlags.bIsRCVehicle) {
                    CCrime::ReportCrime(eCrimeType::CRIME_DESTROY_PLANE, this, damager->AsPed());
                } else {
                    CCrime::ReportCrime(eCrimeType::CRIME_DESTROY_VEHICLE, this, damager->AsPed());
                }
            }
            if (weapon == WEAPON_EXPLOSION) {
                m_wBombTimer = CGeneral::GetRandomNumber() & 0x7FF + 1000;
                m_pWhoDetonatedMe = damager->AsPed();
                if (damager) {
                    damager->RegisterReference(reinterpret_cast<CEntity**>(&m_pWhoDetonatedMe));
                }
            } else {
                BlowUpCar(damager, false);
            }
        } else {
            const float healthBefore = m_fHealth;
            m_fHealth -= intensity;
            if (notsa::contains({ STATUS_PLAYER, STATUS_SIMPLE, STATUS_PHYSICS}, GetStatus()) && damager && damager->GetIsTypePed()) {
                AddVehicleDamageWeaponEventResponse(m_pDriver);
                for (auto& passenger : GetMaxPassengerSeats()) {
                    AddVehicleDamageWeaponEventResponse(passenger);
                }
            }
            if (IsAutomobile() && healthBefore >= 250.0f && m_fHealth < 250.0f) {
                AsAutomobile()->m_damageManager.SetEngineStatus(225u);
                AsAutomobile()->m_pExplosionVictim = damager->AsPed();
                if (damager) {
                    damager->RegisterReference(reinterpret_cast<CEntity**>(&AsAutomobile()->m_pExplosionVictim));
                }
            }
        }
    }

    if (vehicleFlags.bIsLawEnforcer && damager == FindPlayerPed()) {
        FindPlayerPed()->SetWantedLevelNoDrop(eWantedLevel::WANTED_LEVEL_1);
    }
}

// 0x6D82F0
void CVehicle::KillPedsGettingInVehicle() {
    for (auto& ped : GetPedPool()->GetAllValid()) {
        if (ped.bInVehicle || ped.bIsStanding) {
            continue;
        }

        if (const auto task = static_cast<CTaskComplexEnterCar*>(ped.GetTaskManager().Find<CTaskComplexEnterCarAsPassenger, CTaskComplexEnterCarAsDriver>());
            !task || task->GetTargetCar() != this
        ) {
            continue;
        }

        CPedDamageResponseCalculator dmgRespCalc{ &ped, 1000.f, WEAPON_EXPLOSION, PED_PIECE_TORSO, false };
        CEventDamage dmgEvent{ &ped, CTimer::GetTimeInMS(), WEAPON_EXPLOSION, PED_PIECE_TORSO, 0, false, (bool)ped.bInVehicle };
        if (dmgEvent.AffectsPed(&ped)) {
            dmgRespCalc.ComputeDamageResponse(&ped, dmgEvent.m_damageResponse, true);
        } else {
            dmgEvent.m_damageResponse.m_bDamageCalculated = true;
        }
        ped.GetEventGroup().Add(&dmgEvent);
    }
}

// 0x6D8470
bool CVehicle::UsesSiren() {
    switch (m_nModelIndex) {
    case MODEL_FIRETRUK:
    case MODEL_AMBULAN:
    case MODEL_MRWHOOP:
        return true;
    case MODEL_RHINO:
        return false;
    default:
        return IsLawEnforcementVehicle() != false;
    }
}

// 0x6D84D0
bool CVehicle::IsSphereTouchingVehicle(CVector posn, float radius) {
    const auto cm = GetColModel();
    const auto dist = posn - GetPosition();

    const auto dotRight = DotProduct(dist, GetRight());
    if (dotRight < cm->m_boundBox.m_vecMin.x - radius ||
        dotRight > cm->m_boundBox.m_vecMax.x + radius
    ) {
        return false;
    }

    const auto dotFwd = DotProduct(dist, GetForward());
    if (dotFwd < cm->m_boundBox.m_vecMin.y - radius ||
        dotFwd > cm->m_boundBox.m_vecMax.y + radius
    ) {
        return false;
    }

    const auto dotUp = DotProduct(dist, GetUp());
    if (dotUp < cm->m_boundBox.m_vecMin.z - radius ||
        dotUp > cm->m_boundBox.m_vecMax.z + radius
    ) {
        return false;
    }

    return true;
}

// 0x6D85F0
void CVehicle::FlyingControl(eFlightModel flightModel, float leftRightSkid, float steeringUpDown, float steeringLeftRight, float accelerationBreakStatus) {
    constexpr auto MARKER_FOR_AUTOMOBILE_CONTROLS = -9999.9902f;
    constexpr auto RCBARON_FORM_LIFT_LIMIT        = 0.5f; // 0x8D3670

    if (!m_pFlyingHandlingData || CTimer::GetTimeStep() <= 0.f) {
        return;
    }

    const auto driverPad      = (GetStatus() == STATUS_PLAYER && m_pDriver && m_pDriver->IsPlayer()) ? m_pDriver->AsPlayer()->GetPadFromPlayer() : nullptr;
    const auto windVelocity   = IsMissionVehicle() ? CVector{} : -CWeather::WindDir * m_pFlyingHandlingData->m_fWindMult;
    const auto velocityAirRel = m_vecMoveSpeed + windVelocity; // relative to the wind, where windMult is our drag coeff
    const auto comWorld       = GetMatrix().TransformVector(m_vecCentreOfMass); // world center of mass

    switch (flightModel) {
    case FLIGHTMODEL_DODO_CLIPPED: {
        const float airSpeed = velocityAirRel.Magnitude();
        const float fwdSpeed = DotProduct(velocityAirRel, GetForward());
        const float someScale = sq(fwdSpeed) * velocityAirRel.SquaredMagnitude();

        const float sideSpeed = -1.0f * DotProduct(velocityAirRel, GetRight());
        const float sideFraction = sideSpeed / airSpeed;

        const float yawMoment = (m_fSteerAngle * 0.001f + sideFraction * 0.003f) * someScale * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(yawMoment * GetRight(), -4.0f * GetForward());

        const float sideForce = CTimer::GetTimeStep() * m_fMass * someScale * sideFraction * 0.2f;
        CPhysical::ApplyMoveForce(sideForce * GetRight());
        CPhysical::ApplyTurnForce(sideForce * GetRight(), 2.0f * GetUp());

        const float upSpeed = -1.0f * DotProduct(velocityAirRel, GetUp());
        const float upFraction = upSpeed / airSpeed;

        const float steerUpDown = driverPad ? -1.0f * (float)driverPad->GetSteeringUpDown() / 128.f : 0.0f;
        const float pitchMoment = (steerUpDown * 0.001f + upFraction * 0.002f) * someScale * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(pitchMoment * GetUp(), -4.0f * GetForward());

        float liftForce = (upFraction * 3.5f + 0.5f) * m_fMass * CTimer::GetTimeStep() * someScale * 0.05f;

        const float instGravityForce = m_fMass * 0.008f * CTimer::GetTimeStep();
        if ((GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_REMOTE_CONTROLLED) && instGravityForce < liftForce) {
            if (CVehicle::HeightAboveCeiling(GetPosition().z, flightModel) > 0.0f) {
                liftForce = instGravityForce * 0.9f;
            }
        }

        CPhysical::ApplyMoveForce(liftForce * GetUp());
        CPhysical::ApplyTurnForce(liftForce * GetUp(), comWorld + 2.0f * GetUp());
        m_vecTurnSpeed.y *= std::pow(0.9f, CTimer::GetTimeStep());
        break;
    }
    case FLIGHTMODEL_RCPLANE:
    case FLIGHTMODEL_PLANE:
    case FLIGHTMODEL_PLANE_LOWPOWER:
    case FLIGHTMODEL_PLANE_GLIDER: {
        if (leftRightSkid == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            leftRightSkid = 0.0f;
            if (driverPad) {
                leftRightSkid = (float)driverPad->GetSteeringLeftRight() / 128.f;
            }
        }
        if (steeringUpDown == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            steeringUpDown = 0.0f;
            if (driverPad) {
                steeringUpDown = (float)driverPad->GetSteeringUpDown() / 128.f;
                const auto gunUpDown = (float)driverPad->GetCarGunUpDown();
                if (std::abs(gunUpDown) > 1.f) {
                    steeringUpDown = -gunUpDown / 128.f;
                }
            }
        }
        if (accelerationBreakStatus == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            accelerationBreakStatus = 0.0f;
            if (driverPad) {
                accelerationBreakStatus = float(driverPad->GetAccelerate() - driverPad->GetBrake()) / 255.f;
            }
        }

        const float steerAngle = std::atan2(steeringUpDown, leftRightSkid);
        float steerMult  = 1.0f;

        constexpr auto ANGLE_LIMIT = DegreesToRadians(45.0f);

        if (steerAngle > -ANGLE_LIMIT && steerAngle <= ANGLE_LIMIT) {
            steerMult /= std::cos(steerAngle);
        } else if (steerAngle > ANGLE_LIMIT && steerAngle <= 3.0f * ANGLE_LIMIT) {
            steerMult /= std::cos(steerAngle - HALF_PI);
        } else if (steerAngle > 3.0f * ANGLE_LIMIT) {
            steerMult /= std::cos(steerAngle - PI);
        } else if (steerAngle <= -3.0f * ANGLE_LIMIT) {
            steerMult /= std::cos(steerAngle + PI);
        } else if (steerAngle > -3.0f * ANGLE_LIMIT && steerAngle < -ANGLE_LIMIT) {
            steerMult /= std::cos(steerAngle + HALF_PI);
        }

        leftRightSkid *= steerMult;
        steeringUpDown *= -steerMult;

        const CVector tailOffset = GetForward() * GetColModel()->m_boundBox.m_vecMin.y;
        const float fwdSpeed = DotProduct(velocityAirRel, GetForward());

        if (flightModel == FLIGHTMODEL_RCPLANE) {
            CPhysical::ApplyMoveForce(CVector(0.0f, 0.0f, 0.004f) * m_fMass * CTimer::GetTimeStep());
        }

        const bool groundedOrSkimming =
            IsAutomobile() && accelerationBreakStatus <= 0.0f &&
            (ModelIndices::IsVortex(GetModelIndex())
             || AsAutomobile()->IsAnyWheelMakingContactWithGround()
             || (ModelIndices::IsSkimmer(GetModelIndex()) && physicalFlags.bSubmergedInWater && fwdSpeed <= 0.2f));

        float thrust = 0.0f;
        if (groundedOrSkimming) {
            // reversing/braking on the ground or water: no fallOff applied
            if (accelerationBreakStatus != 0.0f && DotProduct(GetForward(), m_vecMoveSpeed) < 0.02f) {
                thrust = std::min(accelerationBreakStatus - fwdSpeed * 7.76f, 0.0f) * m_pFlyingHandlingData->m_fThrust;
            }
        } else {
            thrust = ModelIndices::IsVortex(GetModelIndex())
                ? accelerationBreakStatus * m_pFlyingHandlingData->m_fThrust
                : (1.0f + accelerationBreakStatus) * m_pFlyingHandlingData->m_fThrust * 0.5f;

            if (fwdSpeed > 0.0f && m_pFlyingHandlingData->m_fThrustFallOff < 1.0f) {
                const float fo = m_pFlyingHandlingData->m_fThrustFallOff;
                const float falloff = (fo < 0.0f) // fpu 0x6D8F64
                    ? sq(fwdSpeed + fo) * 3.0f
                    : sq(fwdSpeed - fo) * 0.65f;
                thrust *= std::max(1.0f - falloff, 0.0f);
            }
        }

        if (flightModel == FLIGHTMODEL_PLANE_LOWPOWER) {
            thrust *= 0.3f;
        } else if (flightModel == FLIGHTMODEL_PLANE_GLIDER) {
            thrust *= 0.1f;
        }

        CVector thrustDir = GetForward();
        if (IsAutomobile() && GetModelIndex() == MODEL_HYDRA) { // + automobile check
            // modify fwdDir to be adjusted by the nozzle thrust
            const float nozzleAngle = ((float)AsAutomobile()->m_wMiscComponentAngle * HALF_PI) / (float)CPlane::HARRIER_NOZZLE_ROTATE_LIMIT;
            thrustDir = GetUp() * std::sin(nozzleAngle) + GetForward() * std::cos(nozzleAngle);
        }

        CPhysical::ApplyMoveForce(thrustDir * thrust * m_fMass * 0.008f * CTimer::GetTimeStep());

        // side forces
        const float sideSpeed = -1.0f * DotProduct(velocityAirRel, GetRight());
        const float sideSlipForce = sideSpeed * std::abs(sideSpeed) * m_pFlyingHandlingData->m_fSideSlip * m_fMass * CTimer::GetTimeStep();
        CPhysical::ApplyMoveForce(GetRight() * sideSlipForce);

        const float tailSideSpeed = -1.0f * DotProduct(CPhysical::GetSpeed(tailOffset), GetRight());
        const float fwdSpeedAdj = ModelIndices::IsVortex(GetModelIndex())
            ? ((fwdSpeed > 0.0f) ? std::max(fwdSpeed, thrust) : std::min(fwdSpeed, thrust))
            : fwdSpeed;
        const float yawAccel = tailSideSpeed * std::abs(tailSideSpeed) * m_pFlyingHandlingData->m_fYawStab;
        const float yawTorque = (yawAccel + fwdSpeedAdj * m_pFlyingHandlingData->m_fYaw * leftRightSkid) * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(GetRight() * yawTorque, tailOffset + comWorld);

        // fpu 0x6D9377
        const float rollTorque = m_pFlyingHandlingData->m_fRoll * fwdSpeed
            * (steeringLeftRight == MARKER_FOR_AUTOMOBILE_CONTROLS ? leftRightSkid : steeringLeftRight)
            * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(GetRight() * rollTorque, GetUp() + comWorld);

        CVector horizontality = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f)); // 0x6D944C
        horizontality = (GetUp().z <= 0.0f) ? -1.0f * horizontality : horizontality;
        const float rollSide = (GetRight().z > 0.0f) ? -1.0f : 1.0f;
        float rollSideTorque = (1.0f - std::abs(GetForward().z)) * (1.0f - DotProduct(horizontality, GetRight())) * rollSide;
        rollSideTorque *= m_pFlyingHandlingData->m_fRollStab * m_fTurnMass * CTimer::GetTimeStep() * 0.5f;
        CPhysical::ApplyTurnForce(GetRight() * rollSideTorque, GetUp() + comWorld); // 0x6D956D

        const float tailUpSpeed = -1.0f * DotProduct(CPhysical::GetSpeed(tailOffset), GetUp());
        const float pitchTorque = (tailUpSpeed * std::abs(tailUpSpeed) * m_pFlyingHandlingData->m_fPitchStab + fwdSpeed * m_pFlyingHandlingData->m_fPitch * steeringUpDown)
             * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(GetUp() * pitchTorque, tailOffset + comWorld); // 0x6D966A
        // z component velocity ratio
        const float upVelRatio = DotProduct(velocityAirRel, GetUp()) / std::max(0.01f, velocityAirRel.Magnitude());
        const float attackAngle = -1.0f * std::asin(std::clamp(upVelRatio, -1.0f, 1.0f));

        if (IsSubPlane() && attackAngle > DegreesToRadians(20.0f)) {
            AsPlane()->m_StallCounter += (uint32)CTimer::GetTimeStepInMS(); // 0x6D9707
        }

        float formLift = m_pFlyingHandlingData->m_fFormLift;
        if (flightModel == FLIGHTMODEL_RCPLANE) {
            constexpr auto RCBaronFormLiftGravityAffected = RCBARON_FORM_LIFT_LIMIT * 0.008f;
            if (sq(fwdSpeed) * formLift > RCBaronFormLiftGravityAffected) {
                formLift = RCBaronFormLiftGravityAffected / sq(fwdSpeed);
            }
        } else if (IsSubPlane() && AsPlane()->m_LandingGearAngle < 1.0f) {
            // less lift when landing gear is down
            formLift *= m_pFlyingHandlingData->m_fGearDownL;
        }
        const float instGravityForce = m_fMass * 0.008f * CTimer::GetTimeStep();
        float liftImpulse = (attackAngle * m_pFlyingHandlingData->m_fAttackLift + formLift) * m_fMass * CTimer::GetTimeStep() * sq(fwdSpeed);
        if (liftImpulse > instGravityForce) {
            const float heightAboveCeiling = CVehicle::HeightAboveCeiling(GetPosition().z, flightModel);
            if (heightAboveCeiling > 0.0f) {
                // prevent plane going off the height limits
                liftImpulse = std::max(0.0f, 1.0f - heightAboveCeiling * 0.02f) * instGravityForce;
            }
        }
        CPhysical::ApplyMoveForce(GetUp() * liftImpulse); // 0x6D9864
        break;
    }
    case FLIGHTMODEL_RCHELI:
    case FLIGHTMODEL_HELI:
    case FLIGHTMODEL_AUTOGYRO: {
        float moveDamping = std::pow(m_pFlyingHandlingData->m_fMoveRes, CTimer::GetTimeStep());
        m_vecMoveSpeed *= moveDamping;
        auto rotorThrust = CVector{}; // thrust of our carrying (main) rotor, see below
        if (accelerationBreakStatus == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            accelerationBreakStatus = 0.0f;
            if (driverPad) {
                accelerationBreakStatus = float(driverPad->GetAccelerate() - driverPad->GetBrake()) / 255.f;
                if (flightModel != FLIGHTMODEL_AUTOGYRO) {
                    const auto carGunUpDown = (float)driverPad->GetCarGunUpDown();
                    if (std::abs((carGunUpDown)) > 1.0f) {
                        accelerationBreakStatus = carGunUpDown / 128.f;
                    }
                }
            }
        }
        if (flightModel == FLIGHTMODEL_AUTOGYRO) {
            /* model is obviously unfinished, while pushing's rotor thrust gives us some resemblance, gyros cannot hover
               also they can have positive pitch with noticeable lift thrust but here you can't really lift by pitching up */
            const float fwdSpeed = DotProduct(velocityAirRel, GetForward());
            const float fallOffThrust = fwdSpeed * m_pFlyingHandlingData->m_fThrustFallOff;
            const float pusherThrust = (fwdSpeed > 0.0f || accelerationBreakStatus > 0.0f)
                ? (accelerationBreakStatus - fallOffThrust) * m_pFlyingHandlingData->m_fThrust
                : std::min(0.0f, accelerationBreakStatus - fallOffThrust * 8.0f) * m_pFlyingHandlingData->m_fThrust;

            CPhysical::ApplyMoveForce(GetForward() * pusherThrust * m_fMass * 0.008f * CTimer::GetTimeStep()); // BUG: no 0.008f here in og, that's why it gains max speed instantly

            CVector rotorThrustDir = (GetUp() - AUTOGYRO_ROTORTILT_ANGLE * GetForward()).Normalized();
            float rotorPusher = DotProduct(velocityAirRel, rotorThrustDir);  // combined up and fwd
            float mainRotorSpeed = 0.22f; // instant rotor start
            if (IsAutomobile()) {
                float& heliRotorSpeed = AsAutomobile()->m_fHeliRotorSpeed;
                rotorPusher = std::clamp(rotorPusher, -AUTOGYRO_ROTORSPIN_MULTLIMIT, 0.0f);
                heliRotorSpeed -= rotorPusher * AUTOGYRO_ROTORSPIN_MULT * CTimer::GetTimeStep();
                heliRotorSpeed *= std::pow(AUTOGYRO_ROTORSPIN_DAMP, CTimer::GetTimeStep());
                heliRotorSpeed = std::clamp(heliRotorSpeed, 0.08f, 0.4f);
                mainRotorSpeed = heliRotorSpeed;
            }
            rotorThrust = rotorThrustDir * (mainRotorSpeed * AUTOGYRO_ROTORLIFT_MULT - rotorPusher * AUTOGYRO_ROTORLIFT_FALLOFF) * m_fMass * 0.008f * CTimer::GetTimeStep();
        } else {
            CVector thrustDir = GetUp();
            if (!vehicleFlags.bHeliMinimumTilt) {
                if (IsAutomobile() && GetModelIndex() == MODEL_HYDRA) { // + automobile check
                    // modify upDir to be adjusted by the nozzle thrust
                    const float nozzleAngle = ((float)AsAutomobile()->m_wMiscComponentAngle * HALF_PI) / (float)CPlane::HARRIER_NOZZLE_ROTATE_LIMIT;
                    thrustDir = GetUp() * std::sin(nozzleAngle) + GetForward() * std::cos(nozzleAngle);
                }
            } else {
                thrustDir.x = std::sin(std::asin(thrustDir.x) * 4.0f);
                thrustDir.y = std::sin(std::asin(thrustDir.y) * 4.0f);
                thrustDir.z = std::cos(std::acos(thrustDir.z) * 4.0f);
            }
            float thrustAxisSpd = DotProduct(velocityAirRel, thrustDir);
            if (thrustAxisSpd > 0.0f) {
                thrustAxisSpd *= 2.0f;
            }
            // dynamic hover compensative force for maintaining altitude
            CPhysical::ApplyMoveForce(CVector(0.0f, 0.0f, 1.0f) * (0.5f - m_vecMoveSpeed.z) * m_fMass * 0.008f * CTimer::GetTimeStep());

            float rotorThrustAccel = (accelerationBreakStatus * m_pFlyingHandlingData->m_fThrust + 0.45f) - thrustAxisSpd * m_pFlyingHandlingData->m_fThrustFallOff;
            const float heightAboveCeiling = CVehicle::HeightAboveCeiling(GetPosition().z, flightModel);
            if (heightAboveCeiling > 0.0f) {
                // prevent heli going off the height limits
                rotorThrustAccel = rotorThrustAccel / (heightAboveCeiling + 10.0f) * 10.0f;
            }
            rotorThrust = thrustDir * rotorThrustAccel * m_fMass * 0.008f * CTimer::GetTimeStep();
        }
        CPhysical::ApplyMoveForce(rotorThrust); // 0x6D9EF4

        float pitchLevelMult{};
        if (GetUp().z <= 0.0f) {
            // tilted from more than 90 deg from right, recover
            const float rollRecStrength = (GetRight().z < 0.0f) ? m_pFlyingHandlingData->m_fFormLift : -1.0f * m_pFlyingHandlingData->m_fFormLift;
            CPhysical::ApplyTurnForce(GetUp() * rollRecStrength * m_pFlyingHandlingData->m_fAttackLift * m_fTurnMass * CTimer::GetTimeStep(), GetRight() + comWorld);

            const float pitchRecStrength = (GetForward().z < 0.0f) ? m_pFlyingHandlingData->m_fFormLift : -1.0f * m_pFlyingHandlingData->m_fFormLift;
            pitchLevelMult = pitchRecStrength * m_pFlyingHandlingData->m_fAttackLift;
        } else {
            const auto windTiltedUp = (CVector(0.0f, 0.0f, 1.0f) + m_pFlyingHandlingData->m_fWindMult * CWeather::WindDir).Normalized();

            const float dotRight = DotProduct(windTiltedUp, GetRight());
            const float rollTilt = std::clamp(dotRight, -m_pFlyingHandlingData->m_fFormLift, m_pFlyingHandlingData->m_fFormLift);
            CPhysical::ApplyTurnForce(GetUp() * -1.0f * rollTilt * m_pFlyingHandlingData->m_fAttackLift * m_fTurnMass * CTimer::GetTimeStep(), GetRight() + comWorld); // 0x6DA068

            const float dotFwd = DotProduct(windTiltedUp, GetForward());
            const float pitchTilt = std::clamp(dotFwd, -m_pFlyingHandlingData->m_fFormLift, m_pFlyingHandlingData->m_fFormLift);
            pitchLevelMult = -1.0f * pitchTilt * m_pFlyingHandlingData->m_fAttackLift;
        }
        CPhysical::ApplyTurnForce(GetUp() * pitchLevelMult * m_fTurnMass * CTimer::GetTimeStep(), GetForward() + comWorld);

        if (steeringUpDown == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            steeringUpDown = 0.0f;
            if (driverPad) {
                steeringUpDown = (float)driverPad->GetSteeringUpDown() / 128.f;
            }
        }
        if (steeringLeftRight == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            steeringLeftRight = 0.0f;
            if (driverPad) {
                steeringLeftRight = CHeli::bHeliControlsCheat
                    ? (float)driverPad->GetLookLeft()
                    : -1.0f * (float)driverPad->GetSteeringLeftRight() / 128.f;
            }
        }
        if (leftRightSkid == MARKER_FOR_AUTOMOBILE_CONTROLS) {
            leftRightSkid = 0.0f;
            if (driverPad) {
                if (CHeli::bHeliControlsCheat) {
                    if (driverPad->GetLookRight()) {
                        steeringLeftRight = -1.0f;
                    }
                    leftRightSkid = (float)driverPad->GetSteeringLeftRight() / 128.f;
                } else {
                    leftRightSkid = driverPad->GetLookLeft() ? -1.0f : (float)driverPad->GetLookRight();
                    const float carGunLeftRight = (float)driverPad->GetCarGunLeftRight();
                    if (std::abs(carGunLeftRight) > 1.0f) {
                        leftRightSkid = carGunLeftRight / 128.f;
                    }
                }
            }
        }
        if (vehicleFlags.bHeliMinimumTilt) {
            const float tiltScaled = std::sin(0.25f * std::asin(m_pFlyingHandlingData->m_fPitch / m_pFlyingHandlingData->m_fAttackLift))
                / m_pFlyingHandlingData->m_fPitch * m_pFlyingHandlingData->m_fAttackLift;
            steeringUpDown *= tiltScaled;
            steeringLeftRight *= tiltScaled;
        }

        const float pitchTorque = steeringUpDown * m_pFlyingHandlingData->m_fPitch * m_fTurnMass * CTimer::GetTimeStep();
        const float rollTorque  = steeringLeftRight * m_pFlyingHandlingData->m_fRoll * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(GetUp() * pitchTorque, GetForward() + comWorld); // 0x6DA58F
        CPhysical::ApplyTurnForce(GetUp() * rollTorque, GetRight() + comWorld);

        const float sideSpeed = -1.0f * DotProduct(velocityAirRel, GetRight());
        const float sideForce = sideSpeed * std::abs(sideSpeed) * m_pFlyingHandlingData->m_fSideSlip * m_fMass * CTimer::GetTimeStep();
        CPhysical::ApplyMoveForce(GetRight() * sideForce);

        const float yawStabTorque = (sideSpeed * std::abs(sideSpeed) * m_pFlyingHandlingData->m_fYawStab + leftRightSkid * m_pFlyingHandlingData->m_fYaw) * m_fTurnMass * CTimer::GetTimeStep();
        const float yawInputTorque = leftRightSkid * m_pFlyingHandlingData->m_fYaw * m_fTurnMass * CTimer::GetTimeStep();
        CPhysical::ApplyTurnForce(GetRight() * yawStabTorque, -1.0f * GetForward() + comWorld);
        CPhysical::ApplyTurnForce(GetForward() * yawInputTorque, GetRight() + comWorld);
        break;
    }
    }

    // resistance
    const CVector turnResistance = Pow(m_pFlyingHandlingData->m_vecTurnRes, CTimer::GetTimeStep());
    CVector localTurnSpeed = GetMatrix().InverseTransformVector(m_vecTurnSpeed);
    float dampExp = 1.0f; // aka damping exponent cause it's used in power below
    switch (flightModel) {
    case FLIGHTMODEL_PLANE:
    case FLIGHTMODEL_PLANE_LOWPOWER:
    case FLIGHTMODEL_PLANE_GLIDER:
        dampExp = m_vecMoveSpeed.Magnitude() * 2.0f;
        break;
    case FLIGHTMODEL_RCPLANE:
        dampExp = m_vecMoveSpeed.Magnitude() * 6.0f;
        break;
    case FLIGHTMODEL_HELI:
    case FLIGHTMODEL_AUTOGYRO:
        dampExp = m_vecMoveSpeed.Magnitude() + 1.0f;
        break;
    default:
        break;
    }

    auto dampDelta = CVector{};
    for (int i = 0; i < 3; ++i) {
        if (m_pFlyingHandlingData->m_vecSpeedRes[i] <= 0.0f) {
            localTurnSpeed[i] *= std::pow(turnResistance[i], dampExp);
        } else {
            dampDelta[i] = std::pow(turnResistance[i] / (sq(localTurnSpeed[i]) * m_pFlyingHandlingData->m_vecSpeedRes[i] + 1.0f), CTimer::GetTimeStep()) * localTurnSpeed[i] - localTurnSpeed[i];
        }
    }
    m_vecTurnSpeed = GetMatrix().TransformVector(localTurnSpeed);
    dampDelta *= dampExp;

    const auto applyResTorque = [&](const float& amount, const CVector& axis, const CVector& pointOffset) {
        if (amount != 0.0f) {
            CPhysical::ApplyTurnForce(-amount * m_fTurnMass * axis, pointOffset + comWorld);
        }
    };
    applyResTorque(dampDelta.x, GetForward(), GetUp());
    applyResTorque(dampDelta.y, GetUp(), GetRight());
    applyResTorque(dampDelta.z, GetRight(), GetForward());

    if (const float moveSpeedSq = m_vecMoveSpeed.SquaredMagnitude(); moveSpeedSq > sq(1.5f)) {
        m_vecMoveSpeed *= 1.5f / std::sqrt(moveSpeedSq);
    }
    if (const float turnSpeedSq = m_vecTurnSpeed.SquaredMagnitude(); turnSpeedSq > sq(0.2f)) {
        m_vecTurnSpeed *= 0.2f / std::sqrt(turnSpeedSq);
    }
}

// 0x6DAF00
// always returns `false`, and `rotorType` is always `-3`
template<typename PtrListType>
bool CVehicle::BladeColSectorList(PtrListType& ptrList, CColModel& colModel, CMatrix& matrix, int16 rotorType, float damageMult) {
    if (ptrList.IsEmpty()) {
        return false;
    }

    // Returns UP vector and thickness vector (in which only 1 component is set and that is the thickness)
    const auto GetRotorDirUpAndThickness = [this, rotorType, &matrix]() -> std::pair<CVector, CVector> {
        // Seems like `rotorType` is just one of the 6 possible directions:
        // down, backwards, left, right, foward, up => -3, -2, -1, 1, 2, 3
        // Not sure how this works in the real world, as the code only uses -3
        assert(rotorType == -3); // NOTSA: Testing my theory (Pirulax)
        switch (rotorType) {
        case -3: return { -matrix.GetUp(),      {  0.0f,  0.0f, -0.2f }, }; // down
        case -2: return { -matrix.GetForward(), {  0.0f, -0.2f,  0.0f }, }; // backwards
        case -1: return { -matrix.GetRight(),   { -0.2f,  0.0f,  0.0f }, }; // left
        case  1: return {  matrix.GetRight(),   {  0.2f,  0.0f,  0.0f }, }; // right
        case  2: return {  matrix.GetForward(), {  0.0f,  0.2f,  0.0f }, }; // forward
        case  3: return {  matrix.GetUp(),      {  0.0f,  0.0f,  0.2f }, }; // up
        default: NOTSA_UNREACHABLE("Unknown rotorType");
        }
    };

    const auto [rotorUp, rotorSizeOS] = GetRotorDirUpAndThickness();
    const auto rotorSize              = matrix.TransformVector(rotorSizeOS);
    const auto colModelCenter         = matrix.TransformPoint(colModel.GetBoundCenter());
    const auto& thisPosn              = GetPosition();

    for (auto* entity : ptrList) {
        if (static_cast<CEntity*>(entity) == static_cast<CEntity*>(this) || !entity->m_bUsesCollision) {
            continue;
        }

        if (entity->IsScanCodeCurrent()) {
            continue;
        }
        entity->SetCurrentScanCode();

        auto entityCM = entity->GetIsTypePed()
            ? entity->GetModelInfo()->AsPedModelInfoPtr()->AnimatePedColModelSkinned(entity->GetRpClump())
            : entity->GetColModel();

        if (!entityCM) {
            continue;
        }

        if (entity->GetIsTypeObject() && entity->AsObject()->m_nObjectType == eObjectType::OBJECT_TEMPORARY) {
            continue;
        }

        const auto numColls = CCollision::ProcessColModels(
            matrix, colModel,
            entity->GetMatrix(), *entityCM,
            CWorld::m_aTempColPts,
            nullptr,
            nullptr,
            false
        );
        if (numColls <= 0) {
            continue;
        }

        if (entity->GetIsTypePed()) { // 0x6DB207
            auto& ped = *entity->AsPed();

            const auto dirToPed = (GetPosition() - ped.GetPosition()).Normalized();

            if (!ped.m_pAttachedTo) { // 0x6DB24C
                ped.ApplyMoveForce(CVector{ CVector2D{dirToPed} * -5.f, 5.f });
            }

            CEventDamage dmgEvent{ // 0x6DB2CE
                this,
                CTimer::GetTimeInMS(),
                WEAPON_RUNOVERBYCAR,
                PED_PIECE_TORSO,
                static_cast<uint8>(ped.GetLocalDirection(dirToPed)),
                false,
                false
            };
            dmgEvent.ComputeDamageResponseIfAffectsPed( // 0x6DB326
                &ped,
                { this, 1000.f, WEAPON_RUNOVERBYCAR, PED_PIECE_TORSO, false },
                true
            );
            ped.GetEventGroup().Add(dmgEvent);

            if (CLocalisation::Blood()) { // 0x6DB34D
                if (ped.GetIsOnScreen()) {
                    g_fx.AddBlood(
                        GetPosition() + CVector{ CVector2D{ dirToPed } * 0.35f, 0.6f}, // TODO: Magic 0.6f
                        dirToPed / 100.f,
                        16,
                        ped.m_fContactSurfaceBrightness
                    );
                }
            }
        } else if (entity->m_nModelIndex != eModelID::MODEL_MISSILE) { // 0x6DB44F
            bool  wasAnyCPValid{};
            float automobileCollisionDmgIntensity{};
            CVector cpOnRotor{}; //!< Col point on the rotor

            const auto prevElasticity = std::exchange(m_fElasticity, 1.f);

            for (const auto& cp : CWorld::m_aTempColPts | rng::views::take(numColls)) { // 0x6DB474
                const auto colDir = cp.m_vecPoint - colModelCenter;
                const auto colDirOnRotorUp = DotProduct(colDir, rotorUp);

                if ( std::abs(colDirOnRotorUp) > ROTOR_SEMI_THICKNESS * 2.f
                  && std::abs(colDirOnRotorUp) > std::abs(DotProduct(colDir, cp.m_vecNormal)) * 0.3f
                ) {
                    continue;
                }

                wasAnyCPValid = true;

                     cpOnRotor   = cp.m_vecPoint - rotorUp * colDirOnRotorUp;
                auto colForceDir = rotorSize.Cross(cpOnRotor - colModelCenter) + m_vecMoveSpeed;

                g_fx.AddSparks(
                    cpOnRotor,
                    colForceDir,
                    colForceDir.NormaliseAndMag() * 15.f,
                    16,
                    CVector{},
                    eSparkType::SPARK_PARTICLE_SPARK,
                    0.2f,
                    1.f
                );

                if (IsAutomobile()) {
                    const auto au = AsAutomobile();
                    if (au->m_fHeliRotorSpeed <= 0.15f) {
                        if (au->m_fHeliRotorSpeed < 0.15f / 2.f && au->m_fHeliRotorSpeed > 0.f) {
                            au->m_fHeliRotorSpeed *= -1.f;
                        }
                    } else {
                        ApplySoftCollision(entity, cp, automobileCollisionDmgIntensity);
                        ApplyTurnForce(colForceDir * (m_fTurnMass * -0.0005f), cpOnRotor - colModelCenter);
                        au->m_fHeliRotorSpeed = 0.15f;
                    }
                }

                SetDamagedPieceRecord(
                    std::max(automobileCollisionDmgIntensity, 100.f * m_fMass / 3000.f),
                    entity,
                    cp,
                    1.f
                );
            }

            if (wasAnyCPValid) {
                if (entity->GetIsTypePed() && !CTimer::IsTimeInRange(planeRotorDmgTimeMS - 2000, planeRotorDmgTimeMS)) {
                    const auto ReportCollision = [&](CVector pos) {
                        AudioEngine.ReportCollision(
                            this,
                            entity,
                            SURFACE_CAR_PANEL,
                            SURFACE_CAR,
                            pos,
                            nullptr,
                            0.15f,
                            1.f,
                            false,
                            false
                        );
                    };
                    if (GetStatus() == STATUS_REMOTE_CONTROLLED) {
                        ReportCollision(cpOnRotor);
                    } else if (GetStatus() == STATUS_PLAYER) {
                        const auto& gameCamPos = *TheCamera.GetGameCamPosition();
                        ReportCollision(gameCamPos + (cpOnRotor - gameCamPos).Normalized() * 4.f);
                    }
                    planeRotorDmgTimeMS = CTimer::GetTimeInMS() + CGeneral::GetRandomNumberInRange(150, 250);
                }
            }

            m_fElasticity = prevElasticity;
        }
    }

    return false;
}

// 0x6DBA30
void CVehicle::SetComponentRotation(RwFrame* component, eRotationAxis axis, float angle, bool bSetRotate) {
    if (!component) {
        return;
    }

    CMatrix mat{ RwFrameGetMatrix(component) };

    switch (axis) {
    case AXIS_X: bSetRotate ? mat.SetRotateXOnly(angle) : mat.RotateX(angle, true); break;
    case AXIS_Y: bSetRotate ? mat.SetRotateYOnly(angle) : mat.RotateY(angle, true); break;
    case AXIS_Z: bSetRotate ? mat.SetRotateZOnly(angle) : mat.RotateZ(angle, true); break;
    default:     NOTSA_UNREACHABLE();
    }

    mat.UpdateRW();
}

// 0x6DBBB0
void CVehicle::SetTransmissionRotation(RwFrame* component, float angleL, float angleR, CVector wheelPos, bool isFront) {
    if (component) {
        CMatrix mat(&component->modelling);
        CVector savedPos = mat.GetPosition();
        float angleX = -std::atan2(
            (angleL + angleR) / 2.0f - wheelPos.z,
            mat.GetPosition().y - wheelPos.y
        );
        if (isFront) {
            angleX += PI;
        }
        mat.SetRotateX(angleX);
        mat.RotateY(std::atan2(angleL - angleR, std::fabs(wheelPos.x) + std::fabs(wheelPos.x)));
        mat.GetPosition() += savedPos;
        mat.UpdateRW();
    }
}

// 0x6DBCE0
void CVehicle::ProcessBoatControl(tBoatHandlingData* boatHandling, float* fLastWaterImmersionDepth, bool bCollidedWithWorld, bool bPostCollision) {
    CVector vecBuoyancyTurnPoint{};
    CVector vecBuoyancyForce{};
    if (!mod_Buoyancy.ProcessBuoyancyBoat(this, m_fBuoyancyConstant, &vecBuoyancyTurnPoint, &vecBuoyancyForce, bCollidedWithWorld)) {
        physicalFlags.bSubmergedInWater = false;
        if (IsSubBoat()) {
            AsBoat()->m_nBoatFlags.bBoatInWater = false;
        }
        return;
    }

    bool bOnWater = false;
    // FIX_BUGS ? vehicleFlags.bIsDrowning = false;
    if (CTimer::GetTimeStep() * m_fMass * 0.0008F >= vecBuoyancyForce.z) {
        physicalFlags.bSubmergedInWater = false;
    } else {
        physicalFlags.bSubmergedInWater = true;
        bOnWater = true;

        if (GetUp().z < -0.6F
            && std::fabs(m_vecMoveSpeed.x) < 0.05F
            && std::fabs(m_vecMoveSpeed.y) < 0.05F
        ) {
            vehicleFlags.bIsDrowning = true;
            if (m_pDriver) {
                m_pDriver->physicalFlags.bTouchingWater = true;
                if (m_pDriver->IsPlayer()) {
                    m_pDriver->AsPlayer()->HandlePlayerBreath(true, 1.0F);
                } else {
                    auto damageEvent = CEventDamage(this, CTimer::GetTimeInMS(), eWeaponType::WEAPON_DROWNING, PED_PIECE_TORSO, 0, false, true);
                    if (damageEvent.AffectsPed(m_pDriver)) {
                        auto pedDamageResponseCalc = CPedDamageResponseCalculator(this, CTimer::GetTimeStep(), eWeaponType::WEAPON_DROWNING, PED_PIECE_TORSO, false);
                        pedDamageResponseCalc.ComputeDamageResponse(m_pDriver, damageEvent.m_damageResponse, true);
                    } else {
                        damageEvent.m_damageResponse.m_bDamageCalculated = true;
                    }

                    m_pDriver->GetEventGroup().Add(&damageEvent, false);
                }
            }
        }
    }
    vehicleFlags.bIsDrowning = false; // see above

    // 0x6DBF0A
    auto vecUsedBuoyancyForce = vecBuoyancyForce;
    auto fImmersionDepth = mod_Buoyancy.m_fEntityWaterImmersion;
    if (m_nModelIndex == MODEL_SKIMMER
        && GetUp().z < -0.5F
        && std::fabs(m_vecMoveSpeed.x) < 0.2F
        && std::fabs(m_vecMoveSpeed.y) < 0.2F
    ) {
        vecUsedBuoyancyForce *= 0.03F;
    }
    CPhysical::ApplyMoveForce(vecUsedBuoyancyForce);

    if (bCollidedWithWorld) {
        CPhysical::ApplyTurnForce(vecBuoyancyForce * 0.4F, vecBuoyancyTurnPoint);
    }

    // 0x6DC00B
    if (m_nModelIndex == MODEL_SKIMMER) {
        auto fCheckedMass = CTimer::GetTimeStep() * m_fMass;
        if (m_f2ndSteerAngle != 0.0F
            || (GetForward().z < -0.5F
            && GetUp().z > -0.5F
            && m_vecMoveSpeed.z < -0.15F
            && fCheckedMass * 0.01F / 125.0F < vecBuoyancyForce.z
            && vecBuoyancyForce.z < fCheckedMass * 0.4F / 125.0F)
        ) {
            bOnWater = false;

            auto fTurnForceMult = GetForward().z * m_fTurnMass * -0.00017F * vecBuoyancyForce.z;
            CPhysical::ApplyTurnForce(GetForward() * fTurnForceMult, GetUp());

            auto fMoveForceMult = DotProduct(m_vecMoveSpeed, GetForward()) / -2.0f * m_fMass;
            CPhysical::ApplyMoveForce(GetForward() * fMoveForceMult);

            if (m_f2ndSteerAngle == 0.0F) { // todo: missing checks for CTimer 0x6DC195 ?
                m_f2ndSteerAngle = (float)CTimer::GetTimeInMS() + 300.0F;
            }
            else if (m_f2ndSteerAngle <= (float)CTimer::GetTimeInMS()) {
                m_f2ndSteerAngle = 0.0F;
            }
        }
    }

    // 0x6DC1E2
    if (!bPostCollision && bOnWater && GetUp().z > 0.0F) {
        auto fMoveForce = m_vecMoveSpeed.SquaredMagnitude() * boatHandling->m_fAqPlaneForce * CTimer::GetTimeStep() * vecBuoyancyForce.z * 0.5F;
        if (m_nModelIndex == MODEL_SKIMMER)
            fMoveForce *= (m_GasPedal + 1.0F);
        else if (m_GasPedal <= 0.05F)
            fMoveForce = 0.0F;
        else
            fMoveForce *= m_GasPedal;

        auto fMaxMoveForce = CTimer::GetTimeStep() * boatHandling->m_fAqPlaneLimit * m_fMass / 125.0F;
        fMoveForce = std::min(fMoveForce, fMaxMoveForce);

        auto vecUsedMoveForce = GetUp() * fMoveForce;
        CPhysical::ApplyMoveForce(vecUsedMoveForce);

        auto vecOffset = GetForward() * boatHandling->m_fAqPlaneOffset;
        auto vecTurnPoint = vecBuoyancyTurnPoint - vecOffset;
        CPhysical::ApplyTurnForce(vecUsedMoveForce, vecTurnPoint);
    }

    CPad* pad = nullptr;
    if (GetStatus() == STATUS_PLAYER && m_pDriver && m_pDriver->IsPlayer()) {
        pad = m_pDriver->AsPlayer()->GetPadFromPlayer();
    }

    // 0x6DC3AF
    if (GetUp().z > -0.6F) {
        float fMoveSpeed = 1.0F;
        if (std::fabs(m_GasPedal) <= 0.05F) {
            fMoveSpeed = m_vecMoveSpeed.Magnitude2D();
        }

        if (std::fabs(m_GasPedal) > 0.05F || fMoveSpeed > 0.01F) {
            if (IsSubBoat() && bOnWater && fMoveSpeed > 0.05F) {
                //GetColModel(); Unused call
                AsBoat()->AddWakePoint(GetPosition());
            }

            auto fTraction = 1.0F;
            if (GetStatus() == STATUS_PLAYER) {
                auto fTractionLoss = DotProduct(m_vecMoveSpeed, GetForward()) * m_pHandlingData->m_fTractionBias;
                if (pad->GetHandBrake())
                    fTractionLoss *= 0.5F;

                fTraction = 1.0F - fTractionLoss;
                fTraction = std::clamp(fTraction, 0.0F, 1.0F);
            }

            auto fSteerAngleChange = -(fTraction * m_fSteerAngle);
            auto fSteerAngleSin = std::sin(fSteerAngleChange);
            auto fSteerAngleCos = std::cos(fSteerAngleChange);

            const auto& vecBoundingMin = CEntity::GetColModel()->m_boundBox.m_vecMin;
            CVector vecThrustPoint(0.0F, vecBoundingMin.y * boatHandling->m_fThrustY, vecBoundingMin.z * boatHandling->m_fThrustZ);
            auto vecTransformedThrustPoint = GetMatrix().TransformVector(vecThrustPoint);

            auto vecWorldThrustPos = GetPosition() + vecTransformedThrustPoint;
            float fWaterLevel;
            CWaterLevel::GetWaterLevel(vecWorldThrustPos, fWaterLevel, true); // warn: result not checked
            if (vecWorldThrustPos.z - 0.5F >= fWaterLevel) {
                if (IsSubBoat())
                    AsBoat()->m_nBoatFlags.bBoatEngineInWater = false;
            }
            else {
                auto fThrustDepth = fWaterLevel - vecWorldThrustPos.z + 0.5F;
                fThrustDepth = std::min(sq(fThrustDepth), 1.0F);

                if (IsSubBoat())
                    AsBoat()->m_nBoatFlags.bBoatEngineInWater = true;

                bool bIsSlowingDown = false;
                auto fGasState = std::fabs(m_GasPedal);
                if (fGasState < 0.01F || m_nModelIndex == MODEL_SKIMMER) {
                    bIsSlowingDown = true;
                }
                else {
                    if (fGasState < 0.5F)
                        bIsSlowingDown = true;

                    auto fSteerAngle = std::fabs(m_fSteerAngle);
                    CVector vecSteer(-fSteerAngleSin, fSteerAngleCos, -fSteerAngle);
                    CVector vecSteerMoveForce = GetMatrix().TransformVector(vecSteer);
                    vecSteerMoveForce *= fThrustDepth * m_GasPedal * 40.0F * m_pHandlingData->m_transmissionData.m_EngineAcceleration * m_fMass;

                    if (vecSteerMoveForce.z > 0.2F)
                        vecSteerMoveForce.z = sq(1.2F - vecSteerMoveForce.z) + 0.2F;

                    if (bPostCollision) {
                        if (m_GasPedal < 0.0F)
                            vecSteerMoveForce *= CVector(5.0F, 5.0F, 1.0F);

                        vecSteerMoveForce.z = std::max(0.0F, vecSteerMoveForce.z);
                        CPhysical::ApplyMoveForce(vecSteerMoveForce * CTimer::GetTimeStep());
                    }
                    else {
                        CPhysical::ApplyMoveForce(vecSteerMoveForce * CTimer::GetTimeStep());

                        auto vecTurnForcePoint = vecTransformedThrustPoint - (GetUp() * boatHandling->m_fThrustAppZ);
                        CPhysical::ApplyTurnForce(vecSteerMoveForce * CTimer::GetTimeStep(), vecTurnForcePoint);

                        auto fTractionSide = -DotProduct(vecSteerMoveForce, GetRight()) * m_pHandlingData->m_fTractionMultiplier;
                        auto vecTurnForceSide = GetRight() * fTractionSide * CTimer::GetTimeStep();
                        CPhysical::ApplyTurnForce(vecTurnForceSide, GetUp());
                    }

                    //This code does nothing
                    /*if (m_fGasPedal > 0.0F && GetStatus() == eEntityStatus::STATUS_PLAYER) {
                        const auto& vecBoundMin = GetColModel()->m_boundBox.m_vecMin;
                        CVector vecUnkn = CVector(0.0F, vecBoundingMin.y, 0.0F);
                        CVector vecUnknTransformed;
                        Multiply3x3(&vecUnknTransformed, GetMatrix(), &vecUnkn);
                    }*/
                }

                if (!bPostCollision && bIsSlowingDown) {
                    auto fTractionLoss = DotProduct(m_vecMoveSpeed, GetForward()) * m_pHandlingData->m_fTractionLoss;
                    fTractionLoss = std::min(fTractionLoss, m_fTurnMass * 0.01F);

                    if (fGasState > 0.01F) {
                        fTractionLoss *= (0.55F - fGasState);
                        if (GetStatus() == STATUS_PLAYER)
                            fTractionLoss *= 2.6F;
                        else
                            fTractionLoss *= 5.0F;
                    }

                    if (m_GasPedal < 0.0f && fTractionLoss > 0.0f ||
                        m_GasPedal > 0.0f && fTractionLoss < 0.0f
                    ) {
                        fTractionLoss *= -1.0F;
                    }

                    CVector vecTractionLoss(-fSteerAngleSin, 0.0F, 0.0F);
                    vecTractionLoss *= fTractionLoss;
                    CVector vecTractionLossTransformed = GetMatrix().TransformVector(vecTractionLoss);
                    vecTractionLossTransformed *= fThrustDepth * CTimer::GetTimeStep();

                    CPhysical::ApplyMoveForce(vecTractionLossTransformed);
                    CPhysical::ApplyTurnForce(vecTractionLossTransformed, vecTransformedThrustPoint);

                    auto fUsedTimeStep = std::max(CTimer::GetTimeStep(), 0.01F);
                    auto vecTurn = GetRight() * fUsedTimeStep / fTraction * fTractionLoss * fSteerAngleSin * -0.75F;
                    CPhysical::ApplyTurnForce(vecTurn, GetUp());
                }
            }
        }
    }

    if (m_pHandlingData->m_fSuspensionBiasBetweenFrontAndRear != 0.0F) {
        auto right = GetForward().Cross(CVector::ZAxisVector());

        const auto mult =
              DotProduct(right, m_vecMoveSpeed)
            * m_pHandlingData->m_fSuspensionBiasBetweenFrontAndRear
            * CTimer::GetTimeStep()
            * fImmersionDepth
            * m_fMass
            * -0.1F;

        const auto x = right.x * 0.3F;
        right.x -= right.y * 0.3F;
        right.y += x;

        CPhysical::ApplyMoveForce(right * mult);
    }

    if (GetStatus() == STATUS_PLAYER && pad->GetHandBrake()) {
        auto fDirDotProd = DotProduct(m_vecMoveSpeed, GetForward());
        if (fDirDotProd > 0.0F) {
            auto fMoveForceMult = fDirDotProd * m_pHandlingData->m_fSuspensionLowerLimit * CTimer::GetTimeStep() * fImmersionDepth * m_fMass * -0.1F;
            auto vecMoveForce = GetForward() * fMoveForceMult;
            CPhysical::ApplyMoveForce(vecMoveForce);
        }
    }

    if (bOnWater && !bPostCollision && !bCollidedWithWorld) {
        ApplyBoatWaterResistance(boatHandling, fImmersionDepth);
    }

    // 0x6DCD63
    if ((m_nModelIndex != MODEL_SKIMMER || m_f2ndSteerAngle == 0.0F) && !bCollidedWithWorld) {
        auto vecTurnRes = Pow(boatHandling->m_vecTurnRes, CTimer::GetTimeStep());
        m_vecTurnSpeed = GetMatrix().InverseTransformVector(m_vecTurnSpeed);
        m_vecTurnSpeed.y *= vecTurnRes.y;
        m_vecTurnSpeed.z *= vecTurnRes.z;

        float fMult = vecTurnRes.x / (sq(m_vecTurnSpeed.x) * 1000.0F + 1.0F) * m_vecTurnSpeed.x - m_vecTurnSpeed.x;
        fMult *= m_fTurnMass;
        auto vecTurnForce = GetUp() * fMult;

        m_vecTurnSpeed = GetMatrix().TransformVector(m_vecTurnSpeed);
        auto vecCentreOfMass = GetMatrix().TransformVector(m_vecCentreOfMass);
        auto vecTurnPoint = GetForward() + vecCentreOfMass;
        CPhysical::ApplyTurnForce(vecTurnForce, vecTurnPoint);
    }

    // Handle wave collision
    if (!bPostCollision && bOnWater && GetUp().z > 0.0F) {
        auto fWaveMult = floorf((fImmersionDepth - *fLastWaterImmersionDepth) * 10000.0F);
        auto fAudioVolume = fWaveMult * boatHandling->m_fWaveAudioMult;
        if (fAudioVolume > 200.0F)
            m_vehicleAudio.AddAudioEvent(eAudioEvents::AE_BOAT_HIT_WAVE, fAudioVolume);

        if (fWaveMult > 200.0F) {
            auto fZComp = m_vecMoveSpeed.SquaredMagnitude() * fWaveMult / 1000.0F;
            CVector vecWaveMoveForce(0.0F, 0.0F, fZComp);

            vecWaveMoveForce.z = std::min(vecWaveMoveForce.z, m_pHandlingData->m_fBrakeDeceleration - m_vecMoveSpeed.z);
            vecWaveMoveForce.z = std::max(vecWaveMoveForce.z, 0.0F);

            auto fMoveDotProd = DotProduct(m_vecMoveSpeed, GetForward());
            auto fTurnForceMult = fWaveMult * m_pHandlingData->m_fBrakeBias * -0.01F;

            auto vecMoveForce = GetForward() * fTurnForceMult * fMoveDotProd;
            vecWaveMoveForce += vecMoveForce;
            vecWaveMoveForce *= m_fMass;

            CPhysical::ApplyMoveForce(vecWaveMoveForce);
            CPhysical::ApplyTurnForce(vecWaveMoveForce, vecBuoyancyTurnPoint);
        }
    }

    *fLastWaterImmersionDepth = fImmersionDepth;
    if (IsSubBoat()) {
        AsBoat()->m_fxBuoyancyForce = vecBuoyancyForce;
        AsBoat()->m_nBoatFlags.bBoatInWater = bOnWater;
    }
    else if (IsAutomobile()) {
        this->AsAutomobile()->m_fDoomHorizontalRotation = vecBuoyancyForce.Magnitude();
    }
}

// 0x6DD130
void CVehicle::DoBoatSplashes(float fWaterDamping) {
    //return plugin::CallMethod<0x6DD130, CVehicle*, float>(this, fWaterDamping);

    const auto speedDist = m_vecMoveSpeed.SquaredMagnitude();
    if (speedDist <= 0.0025f || GetUp().z <= 0.0f || TheCamera.GetLookingForwardFirstPerson() || !IsVisible()) {
        return;
    }

    if (m_autoPilot.m_nCarMission == MISSION_CRUISE && (CTimer::GetFrameCounter() & 2) != 0) {
        return;
    }

    auto vec = GetPosition() - TheCamera.GetPosition(); // -> DistanceBetweenPoints2D()
    vec.z = 0.0f;
    auto dist = vec.Magnitude();
    if (dist >= 80.0f)
        return;

    auto v9 = std::sqrt(speedDist) * 0.075f * fWaterDamping;
    if (m_nModelIndex == MODEL_SKIMMER) {
        v9 = std::min(v9 * 3.0f, 0.5f);
    } else if (v9 > 1.0f) {
        v9 = 1.0f;
    }

    if (v9 <= 0.15f) {
        return;
    }

    auto v48 = v9 * 0.75f;
    if (m_autoPilot.m_nCarMission == MISSION_CRUISE) {
        auto v10 = v48 + v48;
        if (v10 >= 1.0f)
            v48 = 1.0f;
        else
            v48 = v10;
    }

    auto alpha0 = std::min(v48 * 128.0f, 64.0f);
    if (dist > 50.0f) {
        alpha0 *= (80.0f - dist) * 0.033f;
    }

    FxPrtMult_c particleData(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f);

    auto alpha = alpha0 / 255.0f;
    particleData.m_Color.alpha = alpha >= 1.0f ? 1.0f : alpha;

    auto v12 = v48 * 10.0f;
    auto size = v12 + 0.75f * 0.1f;
    particleData.m_fSize = size >= 1.0f ? 1.0f : size;

    auto life = CGeneral::GetRandomNumberInRange(0.8f, 1.2f) * (v48 + v48 + 0.3f) * 0.2f;
    particleData.m_fLife = life >= 1.0f ? 1.0f : life;

    const CVector& colMin = GetColModel()->GetBoundingBox().m_vecMin;
    const CVector& colMax = GetColModel()->GetBoundingBox().m_vecMax;

    auto X_MULT = 0.7f;
    auto Z_MULT = 0.0f;
    if (m_nModelIndex == MODEL_SKIMMER) {
        X_MULT = 0.25f; // 0x8D3678
        Z_MULT = 0.85f; // 0x8D3674
    }

    auto baseVel = CVector{ -GetForward().x, -GetRight().y, -GetRight().z };

    CVector p0 = m_matrix->TransformPoint({ colMin.x * X_MULT, colMax.y / 2.0f, colMin.z * Z_MULT });
    auto vel0 = baseVel * CGeneral::GetRandomNumberInRange(0.8f, 1.2f);
    vel0 -= GetRight() * CGeneral::GetRandomNumberInRange(0.3f, 0.7f); // minus
    vel0 += GetUp() * CGeneral::GetRandomNumberInRange(0.8f, 1.2f);
    vel0 *= v12;
    g_fx.m_BoatSplash->AddParticle(p0, vel0, 0.0f, particleData);

    CVector p1 = { colMax.x * X_MULT, colMax.y / 2.0f, colMin.z * Z_MULT };
    p1 = m_matrix->TransformPoint(p1);
    auto vel1 = baseVel * CGeneral::GetRandomNumberInRange(0.8f, 1.2f);
    vel1 += GetRight() * CGeneral::GetRandomNumberInRange(0.3f, 0.7f);  // plus
    vel1 += GetUp() * CGeneral::GetRandomNumberInRange(0.8f, 1.2f);
    vel1 *= v12;
    g_fx.m_BoatSplash->AddParticle(p1, vel1, 0.0f, particleData);
}

// 0x6DD6F0
void CVehicle::DoSunGlare() {
    if (physicalFlags.bRenderScorched || GetUp().z < 0.0f
        || GetVehicleAppearance() != eVehicleAppearance::VEHICLE_APPEARANCE_AUTOMOBILE || CWeather::SunGlare <= 0.0f) {
        return;
    }

    // direction to the camera, scaled to length 2 (also used to nudge the corona towards the camera)
    const CVector toCam  = TheCamera.GetPosition() - GetPosition();
    const float   camDist  = toCam.Magnitude();
    const CVector toCamNudge = toCam * (2.0f / camDist);

    // sun direction plus camera direction, projected into the car's local XY plane
    const CVector sunCam = toCamNudge + CTimeCycle::GetVectorToSun();
    const auto glareDir = CVector{ sunCam.Dot(GetRight()), sunCam.Dot(GetForward()), 0.0f }.Normalized();

    // fade, camera must be nearly aligned with the car's forward axis (2D)
    const auto fwd2D = CVector2D{ GetForward() }.Normalized();
    const auto cam2D = CVector2D{ toCamNudge }.Normalized();

    const float alignment = std::abs(fwd2D.Dot(cam2D));
    if (alignment <= 0.99f) {
        return;
    }
    float intensity = alignment > 0.995f
        ? 1.0f
        : (alignment - 0.99f) * 200.0f;

    // fade out when the camera is close
    if (camDist <= 13.0f) {
        return;
    }
    if (camDist <= 30.0f) {
        intensity *= (camDist - 13.0f) / 17.0f;
    }
    intensity *= 0.8f * (1.f/3.f) * CWeather::SunGlare;

    const auto r = static_cast<uint8>((CTimeCycle::GetSunCoreRed() + 2 * 255) * intensity);
    const auto g = static_cast<uint8>((CTimeCycle::GetSunCoreGreen() + 2 * 255) * intensity);
    const auto b = static_cast<uint8>((CTimeCycle::GetSunCoreBlue() + 2 * 255) * intensity);

    // walk collision triangles in pairs, looking for quads
    const auto cd = GetColModel()->m_pColData;
    assert(cd);
    CCollision::CalculateTrianglePlanes(cd);

    for (uint16 i = 0; i <= cd->m_nNumTriangles - 2; i += 2) {
        const CColTriangle& t0 = cd->m_pTriangles[i];
        const CColTriangle& t1 = cd->m_pTriangles[i + 1];

        CVector v[4] = { cd->m_pVertices[t0.vA], cd->m_pVertices[t0.vB], cd->m_pVertices[t0.vC], CVector{} };
        if (v[0].z <= 0.0f) {
            continue; // only checks vertex 0
        }

        // count vertices in t1 that are not in t0 (the 4th vertex of the quad)
        int numExtraVerts = 0;
        for (const uint16 idx : { t1.vA, t1.vB, t1.vC }) {
            if (idx != t0.vA && idx != t0.vB && idx != t0.vC) {
                v[3] = cd->m_pVertices[idx];
                numExtraVerts++;
            }
        }
        if (numExtraVerts != 1) {
            continue; // not a quad
        }

        const CVector center = (v[0] + v[1] + v[2] + v[3]) * 0.25f; // quad center
        // approximate half-size of the quad
        const float halfSize = std::min(std::abs(center.x - v[0].x), std::abs(center.y - v[0].y)) * 1.4f;
        if (halfSize <= 0.6f) {
            continue;
        }
        // corona position moved toward the glare direction
        const CVector corPos = GetMatrix() * (center + glareDir * halfSize) + toCamNudge; // nudge 2 units toward the camera
        CCoronas::RegisterCorona(
            reinterpret_cast<uintptr>(this) + i + 27, // id per quad, also offsetof(CVehicle, m_pRwObject) + 3 = 27
            nullptr,
            r, g, b,
            255,
            corPos,
            CWeather::SunGlare * 0.9f,
            90.0f,
            eCoronaType::CORONATYPE_SHINYSTAR,
            eCoronaFlareType::FLARETYPE_NONE,
            eCoronaReflType::CORREFL_NONE,
            eCoronaLOSCheck::LOSCHECK_OFF,
            eCoronaTrail::TRAIL_OFF,
            0.0f,
            false,
            1.5f,
            false,
            15.0f,
            false,
            false);
    }
}

// 0x6DDF60
void CVehicle::AddWaterSplashParticles() {
    if (!IsPointInSphere(GetPosition(), TheCamera.GetPosition(), 10.f)) {
        return;
    }

    auto fxPrtMult = FxPrtMult_c{ 1.0f, 1.0f, 1.0f, 0.35f, 0.02f, 0.0f, 0.03f };
    const auto& cd = *GetColModel()->m_pColData;
    for (const auto& tri : cd.GetTris()) {
        // Get and transform triangle vertices to world space
        auto vertices = cd.GetTriVertices(tri);
        for (auto& v : vertices) {
            v = m_matrix->TransformPoint(v);
        }

        const auto v0v1 = vertices[1] - vertices[0];
        const auto v1v2 = vertices[2] - vertices[1];

        for (auto i = 1 - (size_t)(CWeather::Rain * -2.f); i > 0; i--) {
            g_fx.m_Splash->AddParticle(
                vertices[0]
                    + v0v1 * CGeneral::GetRandomNumberInRange(0.f, 1.f)
                    + v1v2 * CGeneral::GetRandomNumberInRange(0.f, 1.f),
                {},
                0.f, fxPrtMult
            );
        }
    }
}

// 0x6DE240
void CVehicle::AddExhaustParticles() {
    if (m_bOffscreen)
        return;

    float dist = DistanceBetweenPointsSquared(GetPosition(), TheCamera.GetPosition());
    if (dist > 256.0f || dist > 64.0f && !((CTimer::GetFrameCounter() + m_nModelIndex) & 1)
    ) {
        return;
    }
    auto mi = GetVehicleModelInfo();
    CVector firstExhaustPos = mi->GetModelDummyPosition(DUMMY_EXHAUST);
    CVector secondExhaustPos = firstExhaustPos;
    secondExhaustPos.x *= -1.0f;
    CMatrix entityMatrix (*m_matrix);
    bool bHasDoubleExhaust = m_pHandlingData->m_bDoubleExhaust;
    if (IsSubBike()) {
        auto* bike = AsBike();
        bike->CalculateLeanMatrix();
        entityMatrix = bike->m_mLeanMatrix;
        switch (m_nModelIndex) {
        case MODEL_FCR900:
            if (m_anExtras[0] == 1 || m_anExtras[0] == 2)
                bHasDoubleExhaust = true;
            break;
        case MODEL_NRG500:
            if (!m_anExtras[0] || m_anExtras[0] == 1)
                secondExhaustPos = mi->GetModelDummyPosition(DUMMY_EXHAUST_SECONDARY);
            break;
        case MODEL_BF400:
            if (m_anExtras[0] == 2)
                bHasDoubleExhaust = true;
            break;
        }
    }

    if (firstExhaustPos == 0.0f) {
        return;
    }

    CVector vecParticleVelocity;
    if (DotProduct(GetForward(), m_vecMoveSpeed) >= 0.05f) {
        vecParticleVelocity = m_vecMoveSpeed * 30.0f;
    } else {
        static float randomFactor = CGeneral::GetRandomNumberInRange(-1.8f, -0.9f);
        vecParticleVelocity = randomFactor * GetForward();
    }

    firstExhaustPos = entityMatrix.TransformPoint(firstExhaustPos);
    bool bFirstExhaustSubmergedInWater = false;
    bool bSecondExhaustSubmergedInWater = false;
    float pLevel = 0.0f;
    if (physicalFlags.bTouchingWater && CWaterLevel::GetWaterLevel(firstExhaustPos, pLevel, true) &&
        pLevel >= firstExhaustPos.z) {
        bFirstExhaustSubmergedInWater = true;
    }

    if (bHasDoubleExhaust) {
        secondExhaustPos = entityMatrix.TransformPoint(secondExhaustPos);
        if (physicalFlags.bTouchingWater && CWaterLevel::GetWaterLevel(secondExhaustPos, pLevel, true) &&
            pLevel >= secondExhaustPos.z) {
            bSecondExhaustSubmergedInWater = true;
        }
    }

    if (CGeneral::GetRandomNumberInRange(1.0f, 3.0f) * (m_GasPedal + 1.1f) <= 2.5f)
        return;

    float fMoveSpeed = m_vecMoveSpeed.Magnitude() * 0.5f;
    float particleAlpha = 0.0f;
    if (0.25f - fMoveSpeed >= 0.0f) {
        particleAlpha = 0.25f - fMoveSpeed;
    }
    float fLife = std::max(0.2f - fMoveSpeed, 0.0f);
    FxPrtMult_c fxPrt(0.9f, 0.9f, 1.0f, particleAlpha, 0.2f, 1.0f, fLife);

    for (auto i = 0; i < 2; i++) {
        FxSystem_c* firstExhaustFxSystem = g_fx.m_SmokeII3expand;
        if (bFirstExhaustSubmergedInWater) {
            fxPrt.m_Color.alpha = particleAlpha * 0.5f;
            fxPrt.m_fSize = 0.6f;
            firstExhaustFxSystem = g_fx.m_Bubble;
        }
        firstExhaustFxSystem->AddParticle(firstExhaustPos, vecParticleVelocity, 0.0f, fxPrt, -1.0f, m_fContactSurfaceBrightness);
        if (bHasDoubleExhaust) {
            FxSystem_c* secondExhaustFxSystem = g_fx.m_SmokeII3expand;
            if (bSecondExhaustSubmergedInWater) {
                fxPrt.m_Color.alpha = particleAlpha * 0.5f;
                fxPrt.m_fSize = 0.6f;
                secondExhaustFxSystem = g_fx.m_Bubble;
            }
            secondExhaustFxSystem->AddParticle(secondExhaustPos, vecParticleVelocity, 0.0f, fxPrt, -1.0f, m_fContactSurfaceBrightness);
        }

        if (m_GasPedal > 0.5f && m_nCurrentGear < 3) {
            if (CGeneral::GetRandomNumber() % 2) {
                FxSystem_c* secondaryExhaustFxSystem = g_fx.m_SmokeII3expand;
                if (bFirstExhaustSubmergedInWater) {
                    fxPrt.m_Color.alpha = particleAlpha * 0.5f;
                    fxPrt.m_fSize = 0.6f;
                    secondaryExhaustFxSystem = g_fx.m_Bubble;
                }
                secondaryExhaustFxSystem->AddParticle(firstExhaustPos, vecParticleVelocity, 0.0f, fxPrt, -1.0f, m_fContactSurfaceBrightness);
            } else if (bHasDoubleExhaust) {
                FxSystem_c* secondaryExhaustFxSystem = g_fx.m_SmokeII3expand;
                if (bSecondExhaustSubmergedInWater) {
                    fxPrt.m_Color.alpha = particleAlpha * 0.5f;
                    fxPrt.m_fSize = 0.6f;
                    secondaryExhaustFxSystem = g_fx.m_Bubble;
                }
                secondaryExhaustFxSystem->AddParticle(secondExhaustPos, vecParticleVelocity, 0.0f, fxPrt, -1.0f, m_fContactSurfaceBrightness);
            }
        }
    }
}

// always return false?
// 0x6DE880
bool CVehicle::AddSingleWheelParticles(tWheelState wheelState,
                                       uint32 wheelStatus,
                                       float suspRatio,
                                       float speed,
                                       CColPoint& colPoint,
                                       CVector& pos,
                                       float outsideVector_unused,
                                       eCarWheel wheelIndex,
                                       eSkidmarkType skidmarkType,
                                       bool& bloodState,
                                       eWheelParticleFlags flags)
{
    if (m_bOffscreen) {
        return false;
    }

    const float distToCamSq = DistanceBetweenPointsSquared(GetPosition(), TheCamera.GetPosition());
    if ((distToCamSq > sq(25.0f) && !vehicleFlags.bAlwaysSkidMarks) || suspRatio >= 1.0f) { // suspRatio check from 0x6DE962 moved here
        return false;
    }

    const bool emitParticles = distToCamSq > sq(20.0f)
        ? ((CTimer::GetFrameCounter() + GetModelIndex()) & 3) == 0
        : (distToCamSq <= sq(8.0f) && FindPlayerVehicle()) || ((CTimer::GetFrameCounter() + GetModelIndex()) & 1) == 0;
    const bool inWater = g_surfaceInfos.IsWater(colPoint.m_nSurfaceTypeB) || (physicalFlags.bTouchingWater && [pos] {
                             float waterLevel{};
                             return CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, waterLevel, true, nullptr) && waterLevel >= pos.z;
                         }());

    // metal-on-ground friction effect
    if (wheelStatus == WHEEL_STATUS_BURST
        && (speed > 0.1f || wheelState == WHEEL_STATE_SPINNING)
        && g_surfaceInfos.GetFrictionEffect(colPoint.m_nSurfaceTypeB) == FRICTION_EFFECT_SPARKS) {
        const bool  lowSpeedSpinning = wheelState == WHEEL_STATE_SPINNING && speed < 0.2f;
        const float sparkCount       = lowSpeedSpinning ? 10.0f : 32.0f * speed;

        CVector sparkDir             = lowSpeedSpinning ? GetForward() * -12.0f * m_GasPedal : -50.0f * m_vecMoveSpeed;
        sparkDir.z += 2.5f;
        g_fx.AddSparks(pos, sparkDir, sparkDir.NormaliseAndMag(), static_cast<int32>(sparkCount), m_vecMoveSpeed, SPARK_PARTICLE_SPARK, 0.1f, 0.3f);

        AudioEngine.ReportCollision(this, FindPlayerPed(0), colPoint.m_nSurfaceTypeA, colPoint.m_nSurfaceTypeB, pos, nullptr, 1.0f, 1.0f, false, true);
    }

    CVehicle::MakeDirty(colPoint);

    bool isRearWheel  = false;
    bool isRightWheel = false;
    switch (wheelIndex) {
    case CAR_WHEEL_FRONT_LEFT:
        break;
    case CAR_WHEEL_FRONT_RIGHT:
        isRightWheel = true;
        break;
    case CAR_WHEEL_REAR_LEFT:
    case CAR_WHEEL_VIRTUAL_MIDDLE_LEFT + 1: // exactly 5 and 6 for middle wheels, see CAutomobile's PreRender()
        isRearWheel = true;
        break;
    case CAR_WHEEL_REAR_RIGHT:
    case CAR_WHEEL_VIRTUAL_MIDDLE_RIGHT + 1: // FIXBUGS: according to og logic, 6 or right middle is not a rear wheel
        isRearWheel = isRightWheel = true;
        break;
    default:
        NOTSA_UNREACHABLE_CASE(wheelIndex);
    }

    // scale down smoke for small vehicles, returns true for the one
    const auto ScaleSmokeForSubType = [this](FxPrtMult_c& prt) {
        if (IsSubBike() || IsSubQuad()) {
            prt.m_fSize *= 0.5f;
            return true;
        }
        if (IsSubBMX()) {
            prt.m_fSize *= 0.2f;
            prt.m_fLife *= 0.3f;
            return true;
        }
        return false;
    };
    const auto RandomizeSmokeColor = [](FxPrtMult_c& prt) {
        const float c     = CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
        prt.m_Color.blue  = c;
        prt.m_Color.green = c * 0.9f;
        prt.m_Color.red   = prt.m_Color.green;
    };

    const bool slowEnoughForFx = speed < 1.0f;
    switch (wheelState) {
    case WHEEL_STATE_SPINNING: {
        if (AddWheelDirtAndWater(colPoint, slowEnoughForFx, true, inWater) && emitParticles) {
            FxPrtMult_c prt(0.9f, 0.9f, 1.0f, 0.5f, 1.0f, 1.0f, 0.5f);

            if (m_vecMoveSpeed.Magnitude() > 0.15f) {
                prt.m_Color.alpha = 0.3f;
                prt.m_fSize       = 0.5f;
            }
            ScaleSmokeForSubType(prt);

            const float   gasAbs = std::abs(m_GasPedal);
            const CVector vel    = { CGeneral::GetRandomNumberInRange(0.0f, gasAbs * m_vecMoveSpeed.x * -30.0f),
                                     CGeneral::GetRandomNumberInRange(0.0f, gasAbs * m_vecMoveSpeed.y * -30.0f),
                                     static_cast<float>(CGeneral::GetRandomNumber() % 10'000) * 0.0001f * 0.8f };
            RandomizeSmokeColor(prt);
            g_fx.m_SmokeII3expand->AddParticle(pos, vel, 0.0f, prt, -1.0f, m_fContactSurfaceBrightness, 0.6f, false);
        }
        break;
    }
    case WHEEL_STATE_SKIDDING:
        if (flags & WHEEL_PARTICLE_NOSKIDSMOKE) {
            return false;
        }
        [[fallthrough]];
    case WHEEL_STATE_FIXED: {
        if (speed > 0.03f && AddWheelDirtAndWater(colPoint, slowEnoughForFx, false, inWater) && emitParticles) {
            FxPrtMult_c   prt(0.9f, 0.9f, 1.0f, 0.5f, 0.7f, 1.0f, 0.3f);
            const float   smokeMult = ScaleSmokeForSubType(prt) ? 3.0f : 2.0f;
            const CVector step      = m_vecMoveSpeed * CTimer::GetTimeStep();
            const int32   count     = std::max(1, static_cast<int32>(step.Magnitude() * smokeMult));
            for (int32 i = 0; i < count; ++i) {
                const float t = 1.0f - (float)i / (float)count;
                RandomizeSmokeColor(prt);
                g_fx.m_SmokeII3expand->AddParticle(pos - step * t, CVector(0.0f, 0.0f, 0.5f), 0.3f, prt, -1.0f, m_fContactSurfaceBrightness, 0.6f, false);
            }
        }
        break;
    }
    default: { // WHEEL_STATE_NORMAL (rolling)
        if (speed > 0.03f) {
            AddWheelDirtAndWater(colPoint, slowEnoughForFx, false, inWater);
        }
        // marks are leaved in case of bAlwaysSkidMarks/odd wheel/moving horz/bloodState or forced it (flags & 2)
        const bool isMovingAlwaysSkidder = vehicleFlags.bAlwaysSkidMarks && isRearWheel && m_vecMoveSpeed.Magnitude2D() > 0.04f;
        if (!isMovingAlwaysSkidder && !bloodState && !(flags & WHEEL_PARTICLE_EXTRASKIDS)) {
            return false;
        }
        break;
    }
    }

    if (wheelStatus != WHEEL_STATUS_BURST && !inWater) {
        CVector skidPos = pos;
        if (GetModelIndex() == MODEL_QUAD) { // notsa: suggest to use IsSubQuad() instead
            // shift the skidmark sideways, towards the inside of the wheel
            const CVector quadOff = GetRight() * 0.15f;
            skidPos += isRightWheel ? -quadOff : quadOff;
        }
        CSkidmarks::RegisterOne((uintptr)this + wheelIndex, skidPos, GetForward().x, GetForward().y, skidmarkType, &bloodState, FindWheelWidth(isRearWheel));
    }
    return false;
}

// 0x6DF3D0
bool CVehicle::GetSpecialColModel() {
    if (m_vehicleSpecialColIndex > -1 && m_aSpecialColVehicle[m_vehicleSpecialColIndex] == this) {
        return true;
    }

    const auto specialCMSlot = rng::find(m_aSpecialColVehicle, nullptr);
    if (specialCMSlot == m_aSpecialColVehicle.end()) {
        return false;
    }

    const auto specialCMIdx = rng::distance(m_aSpecialColVehicle.begin(), specialCMSlot);
    m_vehicleSpecialColIndex = specialCMIdx;
    physicalFlags.bAddMovingCollisionSpeed = true;
    *specialCMSlot = this;
    CEntity::RegisterReference(*specialCMSlot);

    auto& cm = m_aSpecialColModel[m_vehicleSpecialColIndex];
    cm.RemoveTrianglePlanes();
    if (!cm.m_pColData) {
        cm.AllocateData();
    }
    cm = *GetModelInfo()->m_pColModel;

    m_aSpecialHydraulicData[specialCMIdx].m_fSuspensionExtendedUpperLimit = 100.f;
    rng::fill(m_aSpecialHydraulicData[specialCMIdx].m_aWheelSuspension, 0.0f);
    return true;
}

// 0x6DF930
void CVehicle::RemoveVehicleUpgrade(int32 upgradeModelIndex) {
    const auto miUpgrade = CModelInfo::GetModelInfo(upgradeModelIndex);
    if (!ClearVehicleUpgradeFlags(upgradeModelIndex, miUpgrade->CarMod)) {
        const auto other     = CVehicleModelInfo::ms_linkedUpgrades.FindOtherUpgrade(upgradeModelIndex);
        auto       upgradeId = miUpgrade->CarMod;
        if (miUpgrade->bUsesVehDummy) {
            RemoveReplacementUpgrade(upgradeId);
            if (upgradeId == (uint8)eVehicleMod::UPGRADE_SPOILER) {
                m_fWheelScale = 1.0f;
                RemoveReplacementUpgrade(UPGRADE_BONNET_RIGHT_DAM);
                RemoveReplacementUpgrade(UPGRADE_BONNET_LEFT_DAM);
                RemoveReplacementUpgrade(UPGRADE_SPOILER_DAM);
            }
        } else {
            RpClumpForAllAtomics(GetRpClump(), RemoveUpgradeCB, reinterpret_cast<void*>(upgradeId));
        }
        if (other != -1) {
            const auto miOtherUpgrade = CModelInfo::GetModelInfo(other);
            auto       otherUpgradeId = miOtherUpgrade->CarMod;
            if (miOtherUpgrade->bUsesVehDummy) {
                RemoveReplacementUpgrade(otherUpgradeId);
            } else {
                RpClumpForAllAtomics(GetRpClump(), RemoveUpgradeCB, reinterpret_cast<void*>(otherUpgradeId));
            }
        }
        for (auto& upgrade : m_anUpgrades) {
            if (upgrade == upgradeModelIndex) {
                upgrade = MODEL_INVALID;
            }
        }
    }
}

// 0x6DFA20
void CVehicle::AddUpgrade(int32 modelIndex, int32 upgradeIndex) {
    const auto  miThis      = GetModelInfo()->AsVehicleModelInfoPtr();
    const auto& vehStruct   = miThis->m_pVehicleStruct;
    const auto* upgradePosn = &vehStruct->m_aUpgrades[upgradeIndex];

    const auto  miUpgrade   = CModelInfo::GetModelInfo(modelIndex);
    RwFrame*   parentFrame  = CClumpModelInfo::GetFrameFromId(GetRpClump(), upgradePosn->m_nParentComponentId);
    RpClumpForAllAtomics(GetRpClump(), RemoveUpgradeCB, reinterpret_cast<void*>(upgradeIndex));
    CreateUpgradeAtomic(miUpgrade, upgradePosn, parentFrame, false);
    if (upgradePosn->m_nParentComponentId != 1) {
        if (upgradeIndex != UPGRADE_BONNET) { // todo: check enum names
            switch (upgradeIndex) {
            case UPGRADE_BONNET_LEFT:
                if (vehStruct->m_aUpgrades[UPGRADE_BONNET_LEFT_DAM].m_nParentComponentId != -1) {
                    upgradePosn = &vehStruct->m_aUpgrades[UPGRADE_BONNET_LEFT_DAM];
                }
                break;
            case UPGRADE_BONNET_RIGHT:
                if (vehStruct->m_aUpgrades[UPGRADE_BONNET_RIGHT_DAM].m_nParentComponentId != -1) {
                    upgradePosn = &vehStruct->m_aUpgrades[UPGRADE_BONNET_RIGHT_DAM];
                }
                break;
            case UPGRADE_SPOILER:
                if (vehStruct->m_aUpgrades[UPGRADE_SPOILER_DAM].m_nParentComponentId != -1) {
                    upgradePosn = &vehStruct->m_aUpgrades[UPGRADE_SPOILER_DAM];
                }
                break;
            case UPGRADE_LIGHTS:
                if (vehStruct->m_aUpgrades[UPGRADE_LIGHTS_DAM].m_nParentComponentId != -1) {
                    upgradePosn = &vehStruct->m_aUpgrades[UPGRADE_LIGHTS_DAM];
                }
                break;
            default:
                break;
            }
        } else {
            if (vehStruct->m_aUpgrades[UPGRADE_BONNET_DAM].m_nParentComponentId != -1) {
                upgradePosn = &vehStruct->m_aUpgrades[UPGRADE_BONNET_DAM];
            }
        }
        CreateUpgradeAtomic(miUpgrade, upgradePosn, parentFrame, true);
        if (parentFrame) {
            RwFrameForAllObjects(parentFrame, SetVehicleAtomicVisibilityCB, reinterpret_cast<void*>(eAtomicComponentFlag::ATOMIC_OK));
            RwFrameForAllChildren(parentFrame, SetVehicleAtomicVisibilityCB, reinterpret_cast<void*>(eAtomicComponentFlag::ATOMIC_OK));
        }
        CCustomCarPlateMgr::SetupClumpAfterVehicleUpgrade(GetRpClump(), miThis->m_pPlateMaterial, miThis->m_nPlateType);
    }
}

// NOTSA
void CVehicle::UpdateVehicleLinkImpl(bool isTowing, bool applyFullVelocityAtHookUp, bool applyDistToSpeed) {
    const auto towingVeh     = isTowing ? this : m_pTowingVehicle;
    const auto beingTowedVeh = isTowing ? m_pVehicleBeingTowed : this;
    CVector    towedHitchPos = {}, towingBarPos = {};
    if (towingVeh && beingTowedVeh
        && (isTowing || GetStatus() == STATUS_IS_TOWED || GetStatus() == STATUS_IS_SIMPLE_TOWED)
        && beingTowedVeh->GetTowHitchPos(towedHitchPos, true, towingVeh)
        && towingVeh->GetTowBarPos(towingBarPos, true, beingTowedVeh)) {
        CVector linkDir = towingBarPos - towedHitchPos; // rel to towing
        if (isTowing) {
            linkDir = -linkDir; // or to towed
        }

        if (isTowing
            || (1.0f * (CTimer::GetTimeStep() <= 0.7f ? 0.7f : CTimer::GetTimeStep()) >= linkDir.Magnitude()
                && towingVeh->GetForward().Dot(GetForward()) >= -0.3f
                && towingVeh->GetUp().Dot(GetUp()) >= 0.0f)) {
            if (towingVeh->GetModelIndex() != MODEL_TOWTRUCK && towingVeh->GetModelIndex() != MODEL_TRACTOR
                || (towingVeh->IsAutomobile() && towingVeh->AsAutomobile()->m_wMiscComponentAngle <= ::TOWTRUCK_HOIST_DOWN_LIMIT - 100u)) {
                const CVector towedHitchPosWorld = towedHitchPos - beingTowedVeh->GetPosition();
                const CVector towingBarPosWorld  = towingBarPos - towingVeh->GetPosition();
                const CVector towedHitchPosSpeed = beingTowedVeh->GetSpeed(towedHitchPosWorld);
                const CVector towingBarPosSpeed  = towingVeh->GetSpeed(towingBarPosWorld);
                CVector       speedDiffVec       = towingBarPosSpeed - towedHitchPosSpeed; // rel to towing
                if (isTowing) {
                    speedDiffVec = -speedDiffVec; // or to towed
                }

                if (!applyFullVelocityAtHookUp) {
                    if (applyDistToSpeed) {
                        speedDiffVec = (isTowing ? 0.1f : 0.3f) * std::max(1.0f, CTimer::GetTimeStep()) * linkDir;
                    } else if (isTowing) {
                        speedDiffVec *= (1.0f - m_fMass / (beingTowedVeh->m_fMass + m_fMass)) * 0.5f;
                    }
                }
                if (beingTowedVeh->IsSubTrailer() && beingTowedVeh->AsTrailer()->m_fTrailerTowedRatio == ::BAGGAGE_TRAILER_TOWED_RATIO) {
                    speedDiffVec -= speedDiffVec.Dot(beingTowedVeh->GetUp()) * beingTowedVeh->GetUp();
                }
                const CVector& thisLinkPosWorld = (isTowing ? towingBarPosWorld : towedHitchPosWorld);
                const CVector  thisComDir       = thisLinkPosWorld - GetMatrix().TransformVector(m_vecCentreOfMass);
                const CVector  turnForce        = CPhysical::GetMass(thisComDir, speedDiffVec.Normalized()) * speedDiffVec;

                CPhysical::ApplyForce(turnForce, thisLinkPosWorld, true);

                if (isTowing) {
                    m_nFakePhysics = 0u; // don't any static frames for towing
                }
            }
        } else if (!isTowing) {
            BreakTowLink();
        }
    } else if (!isTowing) {
        BreakTowLink();
    }
}

// 0x6DFC50
void CVehicle::UpdateTrailerLink(bool applyFullVelocityAtHookUp, bool applyDistToSpeed) {
    UpdateVehicleLinkImpl(false, applyFullVelocityAtHookUp, applyDistToSpeed);
}

// 0x6E0050
void CVehicle::UpdateTractorLink(bool applyFullVelocityAtHookUp, bool applyDistToSpeed) {
    UpdateVehicleLinkImpl(true, applyFullVelocityAtHookUp, applyDistToSpeed);
}

// 0x6E0400
CEntity* CVehicle::ScanAndMarkTargetForHeatSeekingMissile(CEntity* preferredExistingTarget) {
    const auto target = CWeapon::PickTargetForHeatSeekingMissile(GetPosition(), GetForward(), 1.2f, this, true, preferredExistingTarget);
    const auto lastCheckTime = IsSubPlane()
        ? (notsa::bugfixes::CVehicle_ScanAndMarkTargetForHeatSeekingMissile_NotProperlyStashedLOSTimestamps
            ? AsPlane()->m_LastHSMissileLOSTime
            : AsPlane()->m_LastHSMissileLOSTime == 0)
        : 0u;
    bool isLOSClear = true;
    if (target && CTimer::GetTimeInMS() - lastCheckTime > 1000u) {
        const bool usesCollision = m_bUsesCollision;
        const bool targetCollision = target->m_bUsesCollision;
        m_bUsesCollision = false;
        target->m_bUsesCollision = false;

        isLOSClear = CWorld::GetIsLineOfSightClear(GetPosition(), target->GetPosition(), true, true, false, true, false, true);

        m_bUsesCollision         = usesCollision;
        target->m_bUsesCollision = targetCollision;

        if (IsSubPlane()) {
            AsPlane()->m_LastHSMissileLOSTime = notsa::bugfixes::CVehicle_ScanAndMarkTargetForHeatSeekingMissile_NotProperlyStashedLOSTimestamps
                ? CTimer::GetTimeInMS()
                : CTimer::GetTimeInMS() > 1;
            AsPlane()->m_LastHSMissileLOS     = isLOSClear;
        }
    } else if (IsSubPlane()) {
        isLOSClear = AsPlane()->m_LastHSMissileLOS;
    }

    if (!isLOSClear) {
        CWeaponEffects::ClearCrossHairImmediately(0);
        return nullptr;
    }

    if (!target || GetStatus() != STATUS_PLAYER) {
        CWeaponEffects::ClearCrossHairImmediately(0);
        return target;
    }

    CWeaponEffects::MarkTarget(0, target->GetPosition(), 255u, 255u, 255u, 100u, 1.3f, true);
    return target;
}

// NOTSA
void CVehicle::FireMissleTypeImpl(CEntity* targetEntity, eCarWeapon missle, eOrdnanceType type, bool useRateLimit) {
    auto& selOrdnanceTimer = (type == ORDNANCE_TYPE_PRIMARY) ? m_nProjectileWeaponFiringTime : m_nAdditionalProjectileWeaponFiringTime;
    if (!useRateLimit || CTimer::GetTimeInMS() > selOrdnanceTimer + CVehicle::GetPlaneOrdnanceRateOfFire(type)) {
        CVector ordnancePos = CVehicle::GetPlaneOrdnancePosition(type);
        switch (missle) {
        case CAR_WEAPON_FREEFALL_BOMB:
        case CAR_WEAPON_LOCK_ON_ROCKET: {
            if (m_nOrdnanceCycleIndex++ % 2) { // notsa - originally inverse each frame, this method is effectively the same
                ordnancePos.x = -ordnancePos.x;
            }
            CVector projPos = m_matrix->TransformPoint(ordnancePos); // FIXBUGS/notsa - using full transform not just pos it better
            if (missle == CAR_WEAPON_LOCK_ON_ROCKET) {
                projPos += std::max(0.f, m_vecMoveSpeed.Dot(GetForward())) * GetForward() * CTimer::GetTimeStep();
            }
            CProjectileInfo::AddProjectile(
                this,
                missle == CAR_WEAPON_LOCK_ON_ROCKET ? WEAPON_ROCKET_HS : WEAPON_FREEFALL_BOMB,
                projPos,
                0.0f,
                &GetForward(),
                targetEntity
            );
            break;
        }
        case CAR_WEAPON_DOUBLE_ROCKET: { // notsa - removed hardcoded model checks here since this type of missle is already hardcoded to them...
            CWeapon       weapon{ WEAPON_RLAUNCHER, 5'000u };
            const CVector frameOffset      = std::max(0.f, m_vecMoveSpeed.Dot(GetForward())) * GetForward() * CTimer::GetTimeStep();
            const auto    FireSingleRocket = [&](float xside) {
                weapon.FireProjectile(this, m_matrix->TransformPoint({ xside * ordnancePos.x, ordnancePos.y, ordnancePos.z }) + frameOffset);
            };
            FireSingleRocket(1.0f);
            FireSingleRocket(-1.0f);
            break;
        }
        default:
            return;
        }

        if (m_pDriver && m_pDriver->IsPlayer()) {
            CPad::GetPad(m_pDriver->GetPadNumber())->StartShake(240, 160u, 0u);
        }
        selOrdnanceTimer = CTimer::GetTimeInMS();
    }
}

// 0x6E05C0
void CVehicle::FireHeatSeakingMissile(CEntity* targetEntity, eOrdnanceType type, bool useRateLimit) {
    FireMissleTypeImpl(targetEntity, CAR_WEAPON_LOCK_ON_ROCKET, type, useRateLimit);
}

// 0x6E07E0
void CVehicle::PossiblyDropFreeFallBombForPlayer(eOrdnanceType type, bool useRateLimit) {
    FireMissleTypeImpl(nullptr, CAR_WEAPON_FREEFALL_BOMB, type, useRateLimit);
}

// 0x6E0950
void CVehicle::ProcessSirenAndHorn(bool updateHornCounter) {
    const auto* pad = CPad::GetPad();
    if (UsesSiren()) {
        if (pad->bHornHistory[pad->iCurrHornHistory]) {
            if (pad->bHornHistory[(pad->iCurrHornHistory + 4) % pad->bHornHistory.size()] &&
                pad->bHornHistory[(pad->iCurrHornHistory + 3) % pad->bHornHistory.size()]) {
                m_HornCounter = 1u;
            } else {
                m_HornCounter = 0u;
            }
        } else if (pad->bHornHistory[(pad->iCurrHornHistory + 4) % pad->bHornHistory.size()] &&
                   !pad->bHornHistory[(pad->iCurrHornHistory + 1) % pad->bHornHistory.size()])
        {
            m_HornCounter = 0u;
            vehicleFlags.bSirenOrAlarm = ~vehicleFlags.bSirenOrAlarm;
        } else {
            m_HornCounter = 0u;
        }
    } else if (updateHornCounter && CanUpdateHornCounter()) {
        m_HornCounter = pad->GetHorn();
    }
}

// NOTSA
auto GetDummyFromLightId(eVehicleLightId lightId, bool isFront) -> eVehicleDummy {
    switch (lightId) {
    case eVehicleLightId::MAIN:      return isFront ? DUMMY_LIGHT_FRONT_MAIN : DUMMY_LIGHT_REAR_MAIN;
    case eVehicleLightId::SECONDARY: return isFront ? DUMMY_LIGHT_FRONT_SECONDARY : DUMMY_LIGHT_REAR_SECONDARY;
    default:                         NOTSA_UNREACHABLE_CASE(lightId);
    }
}

// 0x6E0A50
// lightId here refers to an ordinal of entry of one kind dummy subgroup e.g. headlights here
bool CVehicle::DoHeadLightEffect(eVehicleLightId lightId, CMatrix& vehicleMatrix, bool isRight, bool disabledOrAlarm) {
    return DoLightEffectImpl(true, lightId, vehicleMatrix, isRight, disabledOrAlarm, false);
}

// 0x6E0E20
void CVehicle::DoHeadLightBeam(eVehicleLightId lightId, CMatrix& vehicleMatrix, bool isRight) {
    CVector pointModelSpace = GetDummyPositionObjSpace(GetDummyFromLightId(lightId, true));

    if (lightId == eVehicleLightId::SECONDARY && pointModelSpace.IsZero()) {
        return;
    }

    CVector point = vehicleMatrix.GetPosition() + vehicleMatrix.TransformVector(pointModelSpace);
    if (!isRight) {
        point -= 2 * pointModelSpace.x * vehicleMatrix.GetRight();
    }
    const CVector pointToCamDir = (TheCamera.GetPosition() - point).Normalized();
    const auto    alpha         = (uint8)((1.0f - std::fabs(DotProduct(pointToCamDir, vehicleMatrix.GetForward()))) * 32.0f);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,          RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,    RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,             RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,            RWRSTATE(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATESHADEMODE,            RWRSTATE(rwSHADEMODEGOURAUD));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,        RWRSTATE(NULL));
    RwRenderStateSet(rwRENDERSTATECULLMODE,             RWRSTATE(rwCULLMODECULLNONE));
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION,    RWRSTATE(rwALPHATESTFUNCTIONGREATER));
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, RWRSTATE(FALSE));

    const float   angleMult   = ModelIndices::IsForklift(GetModelIndex()) ? 0.5f : 0.15f;
    const CVector lightNormal = (vehicleMatrix.GetForward() - vehicleMatrix.GetUp() * angleMult).Normalized();
    const CVector lightRight  = (CrossProduct(lightNormal, pointToCamDir)).Normalized();
    const CVector lightPos    = point - vehicleMatrix.GetForward() * 0.1f;

    const CVector posn[]      = {
        lightPos - lightRight * 0.05f,
        lightPos + lightRight * 0.05f,
        lightPos + lightNormal * 3.0f - lightRight * 0.5f,
        lightPos + lightNormal * 3.0f + lightRight * 0.5f,
        lightPos + lightNormal * 0.2f
    };
    const uint8 alphas[] = { alpha, alpha, 0, 0, alpha };

    RxObjSpace3DVertex vertices[5];
    for (auto i = 0u; i < std::size(vertices); i++) {
        const RwRGBA color = { 255, 255, 255, alphas[i] };
        RxObjSpace3DVertexSetPreLitColor(&vertices[i], &color);
        RxObjSpace3DVertexSetPos(&vertices[i], &posn[i]);
    }

    if (RwIm3DTransform(vertices, std::size(vertices), nullptr, rwIM3D_VERTEXRGBA | rwIM3D_VERTEXXYZ)) {
        RxVertexIndex indices[] = { 0, 1, 4, 1, 3, 4, 2, 3, 4, 0, 2, 4 };
        RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, indices, std::size(indices));
        RwIm3DEnd();
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,          RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,           RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,              RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,             RWRSTATE(rwBLENDINVSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,     RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATECULLMODE,              RWRSTATE(rwCULLMODECULLBACK));
}

// 0x6E1440
void CVehicle::DoHeadLightReflectionSingle(CMatrix& vehicleMatrix, bool isRight) {
    DoHeadLightReflectionImpl(vehicleMatrix, (eVehicleLightsFlags)0, !isRight, isRight);
}

// 0x6E1600
void CVehicle::DoHeadLightReflectionTwin(CMatrix& vehicleMatrix) {
    DoHeadLightReflectionImpl(vehicleMatrix, eVehicleLightsFlags::VEHICLE_LIGHTS_TWIN, true, true);
}

// NOTSA
void CVehicle::DoHeadLightReflectionImpl(CMatrix& vehicleMatrix, eVehicleLightsFlags flags, bool includeLeft, bool includeRight) {
    const bool doTwin   = (flags & VEHICLE_LIGHTS_TWIN) ? (includeLeft && includeRight) : ModelIndices::IsCombineHarvester(GetModelIndex());
    const bool doSingle = !doTwin && (includeLeft || includeRight);

    if (doTwin || doSingle) {
        auto vehOffset = GetDummyPositionObjSpace(DUMMY_LIGHT_FRONT_MAIN);
        if (doSingle && includeLeft) {
            vehOffset.x *= -1.f;
        }

        const auto  lightFwd2D     = CVector2D(vehicleMatrix.GetForward()).Normalized();
        const float lightSize      = (doSingle && (IsBike() || GetModelId() == MODEL_QUAD))
            ? 1.25f
            : (doTwin ? vehOffset.x : std::fabs(vehOffset.x)) * 4.0f;

        const float offsetDistance = lightSize * 2.0f + 1.0f + vehOffset.y;
        const auto  shdwFront      = lightFwd2D * (lightSize * 2.0f);
        const auto  shdwSide       = (lightFwd2D * lightSize).GetPerpRight();
        auto        lightPos2D     = lightFwd2D * offsetDistance;
        if (doSingle) {
            const auto lightRight2D = CVector2D(vehicleMatrix.GetRight()).Normalized();
            lightPos2D += lightRight2D * vehOffset.x;
        }

        CShadows::StoreCarLightShadow(
            this,
            reinterpret_cast<int32>(&m_matrix) + 2,
            doTwin ? gpShadowHeadLightsTex : gpShadowHeadLightsTex2,
            GetPosition() + CVector(lightPos2D, 2.0f),
            shdwFront.x, shdwFront.y,
            shdwSide.x, shdwSide.y,
            45, 45, 45,
            7.0f
        );
    }
}

// 0x6E1720
void CVehicle::DoHeadLightReflection(CMatrix& vehicleMatrix, eVehicleLightsFlags flags, bool includeLeft, bool includeRight) {
    DoHeadLightReflectionImpl(vehicleMatrix, flags, includeLeft, includeRight);
}

// 0x6E1780
// lightId here refers to an ordinal of entry of one kind dummy subgroup e.g. taillights here
bool CVehicle::DoTailLightEffect(eVehicleLightId lightId, CMatrix& vehicleMatrix, bool isRight, bool disabledOrAlarm, eVehicleLightsFlags flags_unused, bool staticEmission) {
    return DoLightEffectImpl(false, lightId, vehicleMatrix, isRight, disabledOrAlarm, staticEmission);
}

// NOTSA
// headlight/taillight
bool CVehicle::DoLightEffectImpl(bool isFront, eVehicleLightId lightId, CMatrix& vehicleMatrix, bool isRight, bool disabledOrAlarm, bool staticEmission) {
    constexpr auto FRONT_SIZE_ROT_MULT = 0.4f; // 0x8D3684
    constexpr auto REAR_SIZE_ROT_MULT  = 0.2f; // 0x8D3688

    if (disabledOrAlarm) {
        return false;
    }

    if (!isFront) {
        if (IsAutomobile()
            && (GetModelIndex() == MODEL_STALLION || GetModelIndex() == MODEL_SABRE)
            && AsAutomobile()->m_damageManager.GetPanelStatus(ePanels::REAR_BUMPER)) {
            // they have light textures mapped on a bumper
            return false;
        }
    }

    CVector dummyPosObjSpace = GetDummyPositionObjSpace(GetDummyFromLightId(lightId, isFront));

    if (lightId == eVehicleLightId::SECONDARY && dummyPosObjSpace.IsZero()) {
        return false;
    }

    CVector tweakedDummy = dummyPosObjSpace;
    if (isFront) {
        const CVector fwd = GetForwardVector();
        tweakedDummy      = 0.05f * fwd + dummyPosObjSpace;
    }

    if (!isRight) {
        tweakedDummy.x -= 2.0f * dummyPosObjSpace.x;
    }

    const CVector dummyPosWorldSpace = vehicleMatrix * tweakedDummy;

    CVector     dirToCam             = TheCamera.GetPosition() - dummyPosWorldSpace;
    const float distToCam            = dirToCam.NormaliseAndMag();

    const CVector forward            = isFront ? vehicleMatrix.GetForward() : -vehicleMatrix.GetForward();

    const float angle                = DotProduct(dirToCam, forward);
    const float normAngle            = std::sqrt(angle);

    const bool isFullsizeTrain       = IsSubTrain() && GetModelIndex() != MODEL_TRAM;
    const auto RegisterCorona        = [&](uintptr id, uint8 r, uint8 g, uint8 b, uint8 intensity, CVector& pos, float size, eCoronaType type, eCoronaReflType reflType, float camDistLimit) {
        CCoronas::RegisterCorona(id, this, r, g, b, intensity, pos, size, 150.0f * TheCamera.m_fLODDistMultiplier, type, eCoronaFlareType::FLARETYPE_NONE, reflType, eCoronaLOSCheck::LOSCHECK_OFF, eCoronaTrail::TRAIL_OFF, normAngle, false, camDistLimit, false, 15.0f, false, false);
    };

    const float baseCorIntensity       = isFront ? 0.3f : 0.2f;
    const float baseCorRotMult         = isFront ? FRONT_SIZE_ROT_MULT : REAR_SIZE_ROT_MULT;
    const auto [intensity, coronaSize] = [&]() {
        const auto ang       = isFront ? normAngle : angle;

        const auto intensity = ang * 0.5f + baseCorIntensity;
        const auto size      = (1.0f - distToCam * (1.0f / 150.0f)) * ang * baseCorRotMult;

        if (!isFullsizeTrain) {
            return std::pair{ intensity, size };
        }

        const auto trainMult = isFront ? 2.0f : 3.0f;
        return std::pair{ std::min(trainMult * intensity, 1.0f), 4.0f * size };
    }();

    bool isBraking = false;

    if (angle > 0.0f
        && (TheCamera.GetActiveCamera().m_nMode != eCamMode::MODE_1STPERSON || this != FindPlayerVehicle())) {
        if (isFront) {
            const auto fieldAngle = isFullsizeTrain ? 0.85f : 0.9f;

            uint8 lightColorR     = 160u;
            uint8 lightColorG     = 160u;
            uint8 lightColorB     = 140u;

            if (normAngle > fieldAngle && distToCam < 40.0f) {
                const auto coronaSize = isFullsizeTrain ? 0.3f : 0.075f;

                if (m_pHandlingData->m_bHalogenLights) {
                    lightColorR = 150u;
                    lightColorG = 150u;
                    lightColorB = 195u;
                }

                RegisterCorona(reinterpret_cast<uintptr>(&m_placement) + 2 * static_cast<uint32>(lightId) + isRight, lightColorR, lightColorG, lightColorB, 255u, tweakedDummy, coronaSize, eCoronaType::CORONATYPE_HEADLIGHTLINE, eCoronaReflType::CORREFL_NONE, 0.3f);
            }

            if (m_pHandlingData->m_bHalogenLights) {
                lightColorR = static_cast<uint8>(190.0f * intensity);
                lightColorG = static_cast<uint8>(intensity * 255.0f);
            } else {
                lightColorR = static_cast<uint8>(210.0f * intensity);
                lightColorG = static_cast<uint8>(intensity * 195.0f);
            }

            RegisterCorona(reinterpret_cast<uintptr>(this) + 2 * static_cast<uint32>(lightId) + isRight, lightColorR, lightColorR, lightColorG, 128u, tweakedDummy, coronaSize, eCoronaType::CORONATYPE_HEADLIGHT, eCoronaReflType::CORREFL_SIMPLE, 0.5f);
        } else {
            uint8 redIntensity = 0u;

            if (m_pDriver && m_BrakePedal > 0.0f && !vehicleFlags.bIsHandbrakeOn) {
                redIntensity = static_cast<uint8>(128.0f * intensity);
                isBraking    = true;
            } else if (staticEmission) {
                redIntensity = static_cast<uint8>(96.0f * intensity);
                isBraking    = true;
            }

            RegisterCorona(reinterpret_cast<uintptr>(&m_placement.m_vPosn.y) + 2 * static_cast<uint32>(lightId) + isRight, redIntensity, 0, 0, 128u, tweakedDummy, coronaSize, eCoronaType::CORONATYPE_HEADLIGHT, eCoronaReflType::CORREFL_SIMPLE, 0.5f);
        }
    }

    return isFront || isBraking;
}

// 0x6E1A60
void CVehicle::DoVehicleLights(CMatrix& vehicleMatrix, eVehicleLightsFlags flags) {
    auto* asAuto = AsAutomobile();

    if (CVehicle::ms_forceVehicleLightsOff) {
        return;
    }

    const bool lightsStatus = CVehicle::GetVehicleLightsStatus();
    if (lightsStatus != vehicleFlags.bLightsOn && GetStatus() != STATUS_WRECKED) {
        if (GetStatus() != STATUS_ABANDONED || IsSubTrain()) {
            vehicleFlags.bLightsOn = lightsStatus;
        } else if (vehicleFlags.bLightsOn) {
            CVector vecCamPos  = TheCamera.GetPosition();
            CVector vecThisPos = GetPosition();
            if (std::abs(vecCamPos.x - vecThisPos.x) + std::abs(vecCamPos.y - vecThisPos.y) > 100.0f) {
                vehicleFlags.bLightsOn = false;
            }
        }
    }

    bool forceOn  = false;
    bool forceOff = false;

    if (m_nOverrideLights) {
        if (m_nOverrideLights == eVehicleOverrideLightsState::FORCE_CAR_LIGHTS_OFF) {
            vehicleFlags.bLightsOn = false;
        } else if (m_nOverrideLights == eVehicleOverrideLightsState::FORCE_CAR_LIGHTS_ON) {
            forceOn = true;
        }
    }

    if (!CanUpdateHornCounter()) {
        // alarm
        if (CTimer::GetTimeInMS() & 0x100) {
            forceOn = true;
        } else {
            forceOff = true;
        }
    }

    if (!vehicleFlags.bEngineOn) {
        return; // can return earlier; moved from 0x6E1DBE
    }

    if (GetModelIndex() == MODEL_ZR350 && GetStatus() != STATUS_WRECKED) {
        // calculate zr350's pop-up lights rotation
        constexpr auto popUpTarget = 0.69813174f; // aka (2.f / 9.f) * PI rad = 40 deg
        if (vehicleFlags.bLightsOn || forceOn || !CanUpdateHornCounter()) {
            asAuto->m_fPropRotate = notsa::step_up_to(asAuto->m_fPropRotate, popUpTarget, CTimer::GetTimeStep() * 0.01f);
            if (asAuto->m_fPropRotate < popUpTarget) {
                return;
            }
        } else {
            asAuto->m_fPropRotate = notsa::step_down_to(asAuto->m_fPropRotate, 0.0f, CTimer::GetTimeStep() * 0.01f);
        }
    }

    const auto IsLightOk = [&](eVehicleLightsFlags disabledFlag, eLights light) {
        return !(flags & disabledFlag)
            && (flags & VEHICLE_LIGHTS_IGNORE_DAMAGE)
            || IsAutomobile() && asAuto->m_damageManager.GetLightStatus(light) == VEHICLE_LIGHT_OK;
    };

    const bool lightOkFR    = IsLightOk(VEHICLE_LIGHTS_DISABLE_FRONT, LIGHT_FRONT_RIGHT);
    const bool lightOkFL    = IsLightOk(VEHICLE_LIGHTS_DISABLE_FRONT, LIGHT_FRONT_LEFT);
    const bool lightOkRR    = IsLightOk(VEHICLE_LIGHTS_DISABLE_REAR, notsa::bugfixes::CDamageManager_GetLightStatus_IncorrectStatusCheckForLightRR ? LIGHT_REAR_RIGHT : LIGHT_REAR_LEFT);
    const bool lightOkRL    = IsLightOk(VEHICLE_LIGHTS_DISABLE_REAR, LIGHT_REAR_LEFT);

    const auto RenderLights = [&](bool isFrontLight, bool disabledOrAlarmR, bool disabledOrAlarmL, bool staticEmission) {
        bool active = CVehicle::DoLightEffectImpl(isFrontLight, eVehicleLightId::MAIN, vehicleMatrix, true, disabledOrAlarmR, staticEmission);
        if (isFrontLight) {
            m_renderLights.m_bRightFront = active;
        } else {
            m_renderLights.m_bRightRear = active;
        }
        if (active) {
            CVehicle::DoLightEffectImpl(isFrontLight, eVehicleLightId::SECONDARY, vehicleMatrix, true, disabledOrAlarmR, staticEmission);
        }
        if (flags & VEHICLE_LIGHTS_TWIN) {
            active = CVehicle::DoLightEffectImpl(isFrontLight, eVehicleLightId::MAIN, vehicleMatrix, false, disabledOrAlarmL, staticEmission);
            if (isFrontLight) {
                m_renderLights.m_bLeftFront = active;
            } else {
                m_renderLights.m_bLeftRear = active;
            }
            if (active) {
                CVehicle::DoLightEffectImpl(isFrontLight, eVehicleLightId::SECONDARY, vehicleMatrix, false, disabledOrAlarmL, staticEmission);
            }
        }
    };

    // can return earlier; moved from 0x6E2739/0x6E271C
    if (forceOff) {
        return;
    }

    if (!vehicleFlags.bLightsOn && !forceOn) {
        // lights are off - process only dynamic part of taillight effect
        RenderLights(false, !lightOkRR, !lightOkRL, false);
    } else {
        // lights are on - process front lights
        const bool alarmOrDisabledFR = forceOff || !lightOkFR;
        const bool alarmOrDisabledFL = forceOff || !lightOkFL;
        RenderLights(true, alarmOrDisabledFR, alarmOrDisabledFL, false);
        // process static part of taillight effect
        const bool alarmOrDisabledRR = forceOff || !lightOkRR;
        const bool alarmOrDisabledRL = forceOff || !lightOkRL;
        RenderLights(false, alarmOrDisabledRR, alarmOrDisabledRL, true);

        if (!IsSubTrain()) {
            // draw light shadows
            CVehicle::DoHeadLightReflectionImpl(vehicleMatrix, flags, lightOkFL, lightOkFR);
        }

        // add directionals
        if (lightOkFR || lightOkFL) {
            CPointLights::AddLight(
                ePointLightType::PLTYPE_DIRECTIONAL,
                vehicleMatrix.GetPosition(),
                vehicleMatrix.GetForward(),
                20.0f,
                1.0f, 1.0f, 1.0f,
                m_vecMoveSpeed.SquaredMagnitude2D() < 0.2025f ? 0u : 1u
            );
        }

        if ((lightOkRR || lightOkRL)
            && m_BrakePedal > 0.0f
            && !vehicleFlags.bIsHandbrakeOn
            && m_pDriver) {
            CPointLights::AddLight(
                ePointLightType::PLTYPE_DIRECTIONAL,
                GetPosition() + -4.0f * GetForward(),
                -vehicleMatrix.GetForward(),
                10.0f,
                0.1f,  // 0x8D368C, StaticRefs
                0.02f, // 0x8D3690
                0.02f, // 0x8D3694
                0u,
                false,
                this
            );
        }
    }
}

// unused
// 0x6E2900
void CVehicle::FillVehicleWithPeds(bool setClothesToAfro) {
    if (setClothesToAfro) {
        const auto playerPed = FindPlayerPed(PED_TYPE_PLAYER1);
        CStats::SetStatValue(STAT_FAT, 1000.0f);
        playerPed->GetPlayerData()->m_pPedClothesDesc->SetModel("afro", CLOTHES_MODEL_HEAD);
        CClothes::RebuildPlayer(playerPed, false);
    }
    const eModelID modelId = setClothesToAfro ? MODEL_PLAYER : MODEL_WMOST;
    if (!CStreaming::IsModelLoaded(modelId)) {
        CStreaming::RequestModel(modelId, STREAMING_KEEP_IN_MEMORY);
        return;
    }
    const auto AddPedToSeat = [modelId, this](int32 seat) {
        CCarEnterExit::SetPedInCarDirect(
            CPopulation::AddPed(PED_TYPE_CIVFEMALE, modelId, GetPosition(), false),
            this,
            seat,
            true
        );
    };
    if (!m_pDriver || !m_pDriver->IsPlayer()) { // BUGFIX: Added `!m_pDriver`
        m_pDriver = nullptr;
        AddPedToSeat(0);
    }
    for (int32 i = 0; i < m_nMaxPassengers; i++) {
        m_apPassengers[i] = nullptr;
        AddPedToSeat(CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(this, i));
    }
}

// 0x6E2E50
bool CVehicle::DoBladeCollision(CVector pos, CMatrix& matrix, int16 rotorType, float radius, float damageMult) {
    static auto& s_TestBladeCol       = StaticRef<CColModel>(0xC1CD38);
    static auto& s_TestBladeColData   = StaticRef<CCollisionData>(0xC1CD68);
    static auto& s_TestBladeColSphere = StaticRef<CColSphere>(0xC1CD98);

    // Set-up collision model for the blade
    {
        CVector bbMin(pos - CVector(radius, radius, radius));
        CVector bbMax(pos + CVector(radius, radius, radius));

        const auto axis = abs(rotorType) - 1;
        assert(axis >= 0 && axis < 3);
        bbMin[axis] = pos[axis] - ROTOR_SEMI_THICKNESS;
        bbMax[axis] = pos[axis] + ROTOR_SEMI_THICKNESS;

        s_TestBladeCol.m_boundBox.Set(bbMin, bbMax);
        s_TestBladeCol.m_boundSphere.Set(radius, pos);
        s_TestBladeCol.m_pColData = &s_TestBladeColData;

        s_TestBladeColSphere.Set(radius, pos, SURFACE_DEFAULT);

        s_TestBladeColData.m_pSpheres = &s_TestBladeColSphere;
        s_TestBladeColData.m_nNumSpheres = 1;
    }

    bool collided = false;

    CWorld::AdvanceCurrentScanCode();
    CWorld::IterateSectorsOverlappedByRect(CRect{ m_matrix->TransformPoint(pos), radius }, [&](int32 x, int32 y) {
        const auto ProcessSector = [&]<typename PtrListType>(PtrListType& list, float damage) {
            return BladeColSectorList(list, s_TestBladeCol, matrix, rotorType, damage);
        };
        auto& s = CWorld::GetSector(x, y);
        auto& rs = CWorld::GetRepeatSector(x, y);
        collided |= ProcessSector(s.Buildings, damageMult);
        collided |= ProcessSector(rs.Vehicles, damageMult);
        collided |= ProcessSector(rs.Peds, 0.0f);
        collided |= ProcessSector(rs.Objects, damageMult);
        return 1;
    });

    s_TestBladeColData.m_nNumSpheres = 0;
    s_TestBladeCol.m_pColData = nullptr;

    return collided;
}

// 0x6E3290
void CVehicle::AddVehicleUpgrade(int32 upgradeModelIndex) {
    const auto miUpgrade        = CModelInfo::GetModelInfo(upgradeModelIndex);
    int32      resultModelIndex = MODEL_INVALID;
    if (!SetVehicleUpgradeFlags(upgradeModelIndex, miUpgrade->CarMod, resultModelIndex)) {
        const auto other     = CVehicleModelInfo::ms_linkedUpgrades.FindOtherUpgrade(upgradeModelIndex);
        const auto upgradeId = miUpgrade->CarMod;
        if (miUpgrade->bUsesVehDummy) {
            resultModelIndex = GetReplacementUpgrade(upgradeId);
            AddReplacementUpgrade(upgradeModelIndex, upgradeId);
            if (upgradeId == (uint8)eVehicleMod::UPGRADE_SPOILER) { // todo: check enum
                m_fWheelScale = GetModelInfo()->AsVehicleModelInfoPtr()->m_fWheelSizeFront; // store wheel size per instance and do not do shit about it
                AddReplacementUpgrade(upgradeModelIndex, UPGRADE_BONNET_RIGHT_DAM);
                AddReplacementUpgrade(upgradeModelIndex, UPGRADE_BONNET_LEFT_DAM);
                AddReplacementUpgrade(upgradeModelIndex, UPGRADE_SPOILER_DAM);
                if (IsSubAutomobile()) {
                    if (upgradeModelIndex == ModelIndices::MI_OFFROAD_WHEEL) {
                        handlingFlags.bOffroadAbility = true;
                    } else if (!m_pHandlingData->m_bOffroadAbility) {
                        handlingFlags.bOffroadAbility = false;
                    }
                }
            }
        } else {
            resultModelIndex = GetUpgrade(upgradeId);
            AddUpgrade(upgradeModelIndex, upgradeId);
        }
        if (other != -1) {
            const auto miOtherUpgrade = CModelInfo::GetModelInfo(other);
            const auto otherUpgradeId = miOtherUpgrade->CarMod;
            if (miOtherUpgrade->bUsesVehDummy) {
                AddReplacementUpgrade(other, otherUpgradeId);
            } else {
                AddUpgrade(other, otherUpgradeId);
            }
        }
    }
    auto toStore = upgradeModelIndex;
    for (auto& upgrade : m_anUpgrades) {
        if (upgrade == resultModelIndex) {
            upgrade = MODEL_INVALID;
        } else if (upgrade != MODEL_INVALID) {
            continue;
        }
        upgrade = toStore;
        toStore = MODEL_INVALID;
    }
}

// 0x6E3400
void CVehicle::SetupUpgradesAfterLoad() {
    for (auto& upgrade : m_anUpgrades) {
        if (upgrade != MODEL_INVALID) {
            AddVehicleUpgrade(std::exchange(upgrade, MODEL_INVALID));
        }
    }
}

// 0x6E3440
CEntity* CVehicle::GetPlaneWeaponFiringStatus(bool& isFiring, eOrdnanceType& ordnanceType) {
    const auto pad          = CPad::GetPad(CWorld::FindPlayerSlotWithVehiclePointer(this));
    CEntity*   targetEntity = nullptr;
    isFiring                = false;
    ordnanceType            = ORDNANCE_TYPE_NONE;

    switch (m_nModelIndex) {
    case MODEL_HUNTER:
    case MODEL_TORNADO:
    case MODEL_RUSTLER: {
        if (pad->GetCarGunFired() == 2) {
            isFiring = true;
        } else if (m_nModelIndex != MODEL_RUSTLER && pad->CarGunJustDown() == 1) { // to enable freefall bombs for rustler - remove its check
            ordnanceType = ORDNANCE_TYPE_PRIMARY;
        }
        break;
    }
    case MODEL_SEASPAR:
    case MODEL_RCBARON:
    case MODEL_MAVERICK:
    case MODEL_POLMAV:
    case MODEL_CARGOBOB: {
        if ((pad->GetCarGunFired() == 2)
            || (GetModelIndex() == MODEL_RCBARON
                && CVehicle::bDisableRemoteDetonation
                && CCamera::m_bUseMouse3rdPerson
                && pad->GetCarGunFired() == 1)) {
            isFiring = true;
        }
        break;
    }
    case MODEL_HYDRA: {
        auto plane = AsPlane();
        if (pad->CarGunJustDown() == 1 && CTimer::GetTimeInMS() > m_nGunFiringTime + 2000u) {
            CProjectileInfo::AddProjectile(
                this,
                eWeaponType::WEAPON_FLARE,
                GetPosition() - (2.5f * GetForward() + GetUp()),
                0.0f,
                &GetForward(),
                nullptr
            );
            m_nGunFiringTime = CTimer::GetTimeInMS();
        }

        if (!IsSubPlane()) return nullptr;

        if (pad->CarGunJustDown() == 2) {
            if (CWeaponEffects::IsLockedOn(0)
                && plane->m_FireMissilePressedTime
                && (targetEntity = CVehicle::ScanAndMarkTargetForHeatSeekingMissile(plane->m_LastMissileTarget))
                && targetEntity == plane->m_LastMissileTarget
                && CTimer::GetTimeInMS() - plane->m_FireMissilePressedTime > 1500u) {
                ordnanceType = ORDNANCE_TYPE_SECONDARY;
                gCrossHair[0].m_Color.Set(255, 0, 0);
                gCrossHair[0].m_IsLockedOn           = 1.0f;
                gCrossHair[0].m_TimeWhenToDeactivate = 0;
            } else {
                ordnanceType = ORDNANCE_TYPE_PRIMARY;
            }
        } else if (pad->GetEnterTargeting()) {
            plane->m_FireMissilePressedTime = CTimer::GetTimeInMS();
            plane->m_LastMissileTarget      = nullptr;
        } else if (pad->GetTarget()) {
            if (!plane->m_FireMissilePressedTime) {
                plane->m_FireMissilePressedTime = CTimer::GetTimeInMS();
            }
            CEntity* markedTarget = CVehicle::ScanAndMarkTargetForHeatSeekingMissile(plane->m_LastMissileTarget);
            if (!markedTarget || markedTarget != plane->m_LastMissileTarget) {
                plane->m_FireMissilePressedTime = CTimer::GetTimeInMS();
            }
            gCrossHair[0].m_TimeWhenToDeactivate = 0;
            if (CTimer::GetTimeInMS() - plane->m_FireMissilePressedTime <= 1500u) {
                gCrossHair[0].m_Color.Set(255, 255, 255);
                gCrossHair[0].m_IsLockedOn = 0.0f;
            } else {
                gCrossHair[0].m_Color.Set(255, 0, 0);
                gCrossHair[0].m_IsLockedOn = 1.0f;
            }
            plane->m_LastMissileTarget = markedTarget;
        } else {
            plane->m_FireMissilePressedTime = 0u;
            plane->m_LastMissileTarget      = nullptr;
        }
        break;
    }
    default:
        break;
    }
    return targetEntity;
}

// 0x49B010
bool IsValidModForVehicle(uint32 upgradeModelId, CVehicle* vehicle) {
    const auto miVehicle = vehicle->GetModelInfo()->AsVehicleModelInfoPtr();
    const auto miUpgrade = CModelInfo::GetModelInfo(upgradeModelId);

    if (miUpgrade->bUsesVehDummy && miUpgrade->CarMod == (uint8)eVehicleMod::UPGRADE_SPOILER) { // todo: wrong enum value name
        for (auto wheelNum = CVehicleModelInfo::GetNumWheelUpgrades(miVehicle->m_nWheelUpgradeClass); wheelNum-- > 0;) { // reversed order in comp to og
            if (CVehicleModelInfo::GetWheelUpgrade(miVehicle->m_nWheelUpgradeClass, wheelNum) == upgradeModelId) {
                return true;
            }
        }
        return false;
    }

    if (!miUpgrade->bUsesVehDummy && miUpgrade->CarMod == (uint8)17) { // todo: this is stereo and wrong enum match again
        if (vehicle->m_vehicleAudio.m_AuSettings.RadioType != AE_RT_CIVILIAN) {
            return false;
        }
        return vehicle->m_vehicleAudio.m_AuSettings.BassSetting != eBassSetting::BOOST || vehicle->vehicleFlags.bUpgradedStereo;
    }

    return notsa::contains(miVehicle->m_anUpgrades, (int16)upgradeModelId);
}

// 0x6E38F0
bool IsVehiclePointerValid(CVehicle* vehicle) {
    const auto* const pool = GetVehiclePool();
    assert(pool);
    return pool->IsObjectValid(vehicle) && (vehicle->m_nVehicleType == VEHICLE_TYPE_FPLANE || !vehicle->m_pCollisionList.IsEmpty());
}

// 0x6E3950
void CVehicle::ProcessWeapons() {
    if (IsSubPlane() && this == FindPlayerVehicle() && AsPlane()->m_FireMissilePressedTime == 0u) {
        CWeaponEffects::ClearCrossHairImmediately(0);
    }
    CEntity* targetEntity{};
    if (!physicalFlags.bRenderScorched) {
        bool firing = false;
        auto ordnanceType = ORDNANCE_TYPE_NONE;
        if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_REMOTE_CONTROLLED) {
            targetEntity = CVehicle::GetPlaneWeaponFiringStatus(firing, ordnanceType);
            CVehicle::SelectPlaneWeapon(firing, ordnanceType); // inlined in android
        } else if (vehicleFlags.bFireGun) {
            firing = true;
            ordnanceType = (GetModelIndex() == MODEL_HYDRA && m_nVehicleWeaponInUse == CAR_WEAPON_LOCK_ON_ROCKET)
                ? ORDNANCE_TYPE_SECONDARY
                : ORDNANCE_TYPE_PRIMARY;
        }
        switch (m_nVehicleWeaponInUse) {
        case CAR_WEAPON_HEAVY_GUN:
            if (firing) {
                CVehicle::FirePlaneGuns();
            }
            break;
        case CAR_WEAPON_FREEFALL_BOMB:
            if (ordnanceType) {
                CVehicle::PossiblyDropFreeFallBombForPlayer(ordnanceType, true);
            }
            break;
        case CAR_WEAPON_LOCK_ON_ROCKET:
            if (ordnanceType) {
                if (GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_REMOTE_CONTROLLED) {
                    targetEntity = notsa::contains({ MISSION_PLANE_ATTACK_PLAYER, MISSION_PLANE_ATTACK_PLAYER_POLICE, MISSION_PLANE_DOG_FIGHT_PLAYER }, m_autoPilot.m_nCarMission)
                        ? FindPlayerVehicle()
                        : m_autoPilot.m_TargetEntity;
                }
                if (targetEntity) {
                    CVehicle::FireHeatSeakingMissile(targetEntity, ordnanceType, true);
                }
            }
            break;
        case CAR_WEAPON_DOUBLE_ROCKET:
            if (ordnanceType) {
                CVehicle::FireUnguidedMissile(ordnanceType, true);
            }
            break;
        default:
            break;
        }

        if (IsSubHeli() || IsSubPlane()) {
            auto gunParticlesFx = IsSubHeli() ? AsHeli()->m_ppGunflashFx : AsPlane()->m_pGunParticles;
            if (gunParticlesFx) {
               for (int32 i = CVehicle::GetPlaneNumGuns(); i-- > 0;) { // reversed order 
                    if (gunParticlesFx[i]) {
                        gunParticlesFx[i]->SetMatrix(GetModellingMatrix()); // inlined
                    }
                }
            }
        }
    }
}

// 0x73F400
void CVehicle::DoFixedMachineGuns() {
    if (CCamera::GetActiveCamera().m_nDirectionWasLooking != eLookingDirection::LOOKING_DIRECTION_FORWARD)
        return;

    const auto* const driverPad = CPad::GetPad(m_pDriver && m_pDriver->m_nPedType == PED_TYPE_PLAYER2 ? 1 : 0);
    if (driverPad->GetCarGunFired() && !vehicleFlags.bGunSwitchedOff) {
        FireFixedMachineGuns();
    } else if (CTimer::GetTimeInMS() > m_nGunFiringTime + 1400u) {
        m_nAmmoInClip = 20;
    }
}

// 0x73DF00
void CVehicle::FireFixedMachineGuns() {
    if (CTimer::GetTimeInMS() > m_nGunFiringTime + 150u) {
        const auto& fwd2D  = CVector2D{ GetForward() };
        const auto  len    = std::max(0.1f, fwd2D.Magnitude());
        const auto  dir    = fwd2D / len;

        m_nGunFiringTime   = CTimer::GetTimeInMS();

        const auto FireGun = [&](float xOffset) {
            CVector start = GetMatrix() * CVector{ xOffset, 2.5f, 1.0f };                // muzzle pos world space
            CVector target{ start.x + dir.x * 60.0f, start.y + dir.y * 60.0f, start.z }; // aim 60 units straight ahead at the muzzle height
            // fire spread, rand call order keeped - y, x, z
            const auto randY = (float)((uint8)CGeneral::GetRandomNumber() - 128u) * 0.015f;
            const auto randX = (float)((uint8)CGeneral::GetRandomNumber() - 128u) * 0.015f;
            const auto randZ = (float)((uint8)CGeneral::GetRandomNumber() - 128u) * 0.02f;
            target += CVector{ randX, randY, randZ };

            CWeapon::DoTankDoomAiming(this, m_pDriver, &start, &target);
            FireOneInstantHitRound(start, target, 15);
        };

        FireGun(2.0f);  // right gun
        FireGun(-2.0f); // left gun

        AudioEngine.ReportWeaponEvent(AE_WEAPON_FIRE_PLANE, eWeaponType::WEAPON_M4, this);

        if (m_nAmmoInClip-- == 1) {
            m_nAmmoInClip    = 20;
            m_nGunFiringTime = CTimer::GetTimeInMS() + 1400u; // reload delay
        }
    }
}

// 0x741FD0
void CVehicle::DoDriveByShootings() {
    if (!m_pDriver) {
        return;
    }

    const auto playerInfo = m_pDriver->AsPlayer()->GetPlayerInfoForThisPlayerPed();
    if (!playerInfo || !playerInfo->m_bCanDoDriveBy) {
        return;
    }

    const auto* pad = m_pDriver->AsPlayer()->GetPadFromPlayer();
    if (!pad) {
        return;
    }

    CWeapon& weapon = m_pDriver->m_aWeapons[m_pDriver->m_nActiveWeaponSlot];
    const auto* weaponInfo = CWeaponInfo::GetWeaponInfo(weapon.GetType());
    if (weaponInfo->m_nSlot != 4) { // smg
        return;
    }

    const bool isFiring = IsSubBMX() ? pad->GetCarGunFired() == 1 : pad->GetCarGunFired();
    // pick anims
    AssocGroupId animGroup = ANIM_GROUP_DEFAULT;
    AnimationId  animLeft, animRight, animFront;
    bool         hasRideAnimData = false; // bike and quad

    if (const auto rideAnim = GetRideAnimData()) {
        hasRideAnimData = true;
        animGroup = rideAnim->AnimGroup;
        animLeft  = ANIM_ID_BIKE_DRIVEBYLHS;
        animRight = ANIM_ID_BIKE_DRIVEBYRHS;
        animFront = ANIM_ID_BIKE_DRIVEBYFT;
    } else {
        animFront = ANIM_ID_NO_ANIMATION_SET;
        if (vehicleFlags.bLowVehicle) {
            animLeft  = ANIM_ID_DRIVEBYL_L;
            animRight = ANIM_ID_DRIVEBYL_R;
        } else {
            animLeft  = ANIM_ID_DRIVEBY_L;
            animRight = ANIM_ID_DRIVEBY_R;
        }
    }

    weapon.Update(nullptr);

    // look dir
    bool lookLeft  = false;
    bool lookRight = false;

    const auto& activeCam = TheCamera.GetActiveCam();
    if (activeCam.m_nMode == eCamMode::MODE_TOPDOWN || activeCam.m_nMode == eCamMode::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING || TheCamera.m_bObbeCinematicCarCamOn) {
        lookLeft  = pad->GetLookLeft();
        lookRight = pad->GetLookRight();
    } else {
        lookLeft  = activeCam.m_bLookingLeft;
        lookRight = activeCam.m_bLookingRight;
    }

    // bikes/quads have three sides, cars two
    const bool wantsToShoot = hasRideAnimData ? isFiring : (lookLeft || lookRight);
    if (!wantsToShoot || weapon.m_TotalAmmo <= 0u) {
        if (weapon.m_TotalAmmo) {
            weapon.m_AmmoInClip = std::min(weapon.m_TotalAmmo, (uint32)weaponInfo->m_nAmmoClip); // refill the clip and blend driveby anims out
        }
        const auto BlendOut = [&](AnimationId id) {
            if (const auto assoc = RpAnimBlendClumpGetAssociation(m_pDriver->GetRpClump(), id)) {
                assoc->m_BlendDelta = -8.0f;
            }
        };
        BlendOut(animLeft);
        BlendOut(animRight);
        if (hasRideAnimData) {
            BlendOut(animFront);
        }
        return;
    }

    // which anim to play
    AnimationId animToPlay;
    if (lookLeft) {
        animToPlay = animLeft;
    } else if (lookRight) {
        animToPlay = animRight;
    } else {
        assert(hasRideAnimData); // can't be reached otherwise, wantsToShoot would have been false
        animToPlay = animFront;
    }

    auto assoc = RpAnimBlendClumpGetAssociation(m_pDriver->GetRpClump(), animToPlay);
    if (!assoc || assoc->m_BlendDelta < 0.0f) {
        assoc = CAnimManager::BlendAnimation(m_pDriver->GetRpClump(), animGroup, animToPlay, 16.0f);
    }

    // wait until the anim is fully blended in before firing
    if (assoc && (assoc->IsPlaying() || assoc->m_BlendAmount <= 0.99f)) {
        return;
    }

    if (isFiring && CTimer::GetTimeInMS() > weapon.m_TimeForNextShotMs) {
        weapon.FireFromCar(this, lookLeft, lookRight);
        weapon.m_TimeForNextShotMs = CTimer::GetTimeInMS() + 70u;
        m_pDriver->DoGunFlash(250, false);
    }
}

// NOTSA
bool CVehicle::AreAnyOfPassengersFollowerOfGroup(const CPedGroup& group) {
    return rng::any_of(GetMaxPassengerSeats(), [&](CPed* passenger) {
        return group.GetMembership().IsFollower(passenger);
    });
}

/*!
* @notsa
* @return The index of a passenger, or `std::nullopt` if the given ped isn't a passenger.
*/
auto CVehicle::GetPassengerIndex(const CPed* passenger) const -> std::optional<size_t> {
    const auto passengers = GetPassengers();
    const auto it = rng::find(passengers, passenger);
    if (it == passengers.end()) {
        return std::nullopt;
    }
    return (size_t)rng::distance(passengers.begin(), it);
}

bool CVehicle::IsDriverAPlayer() const {
    return m_pDriver && m_pDriver->IsPlayer();
}
