/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#include "StdInc.h"
#include "VehicleRecording.h"
#include "GameLogic.h"

#include "Bike.h"
#include "FxManager.h"
#include "EventVehicleOnFire.h"
#include "Replay.h"
#include "Stats.h"
#include "CullZones.h"
#include "Cheat.h"
#include "CarCtrl.h"
#include "PedIK.h"
#include "EventKnockOffBike.h"
#include "Bmx.h"

#include "Buoyancy.h"



void CBike::InjectHooks() {
    RH_ScopedVirtualClass(CBike, 0x871360, 67);
    RH_ScopedCategory("Vehicle");

    RH_ScopedInstall(Constructor, 0x6BF430);
    RH_ScopedInstall(Destructor, 0x6B57A0);
    RH_ScopedInstall(dmgDrawCarCollidingParticles, 0x6B5A00);
    RH_ScopedInstall(DamageKnockOffRider, 0x6B5A10);
    RH_ScopedInstall(KnockOffRider, 0x6B5F40);
    RH_ScopedInstall(SetRemoveAnimFlags, 0x6B5F50, { .Reversed = false });
    RH_ScopedInstall(ReduceHornCounter, 0x6B5F90);
    RH_ScopedVMTInstall(ProcessAI, 0x6BC930, { .Reversed = false });
    RH_ScopedInstall(ProcessBuoyancy, 0x6B5FB0);
    RH_ScopedInstall(ResetSuspension, 0x6B6740, { .Reversed = false });
    RH_ScopedInstall(GetAllWheelsOffGround, 0x6B6790);
    RH_ScopedInstall(DebugCode, 0x6B67A0);
    RH_ScopedInstall(DoSoftGroundResistance, 0x6B6D40, { .Reversed = false });
    RH_ScopedInstall(PlayHornIfNecessary, 0x6B7130);
    RH_ScopedInstall(CalculateLeanMatrix, 0x6B7150);
    RH_ScopedInstall(ProcessRiderAnims, 0x6B7280);
    RH_ScopedInstall(FixHandsToBars, 0x6B7F90, { .Reversed = false });
    RH_ScopedInstall(PlaceOnRoadProperly, 0x6BEEB0, { .Reversed = false });
    RH_ScopedInstall(GetCorrectedWorldDoorPosition, 0x6BF230, { .Reversed = false });
    RH_ScopedVMTInstall(Fix, 0x6B7050);
    RH_ScopedVMTInstall(BlowUpCar, 0x6BEA10, { .Reversed = false });
    RH_ScopedVMTInstall(ProcessDrivingAnims, 0x6BF400);
    RH_ScopedVMTInstall(BurstTyre, 0x6BEB20, { .Reversed = false });
    RH_ScopedVMTInstall(ProcessControlInputs, 0x6BE310);
    RH_ScopedVMTInstall(ProcessEntityCollision, 0x6BDEA0);
    RH_ScopedVMTInstall(Render, 0x6BDE20);
    RH_ScopedVMTInstall(PreRender, 0x6BD090, { .Reversed = false });
    RH_ScopedVMTInstall(Teleport, 0x6BCFC0);
    RH_ScopedVMTInstall(ProcessControl, 0x6B9250);
    RH_ScopedVMTInstall(VehicleDamage, 0x6B8EC0, { .Reversed = false });
    RH_ScopedVMTInstall(SetupSuspensionLines, 0x6B89B0, { .Reversed = false });
    RH_ScopedVMTInstall(SetModelIndex, 0x6B8970);
    RH_ScopedVMTInstall(PlayCarHorn, 0x6B7080, { .Reversed = false });
    RH_ScopedVMTInstall(SetupDamageAfterLoad, 0x6B7070);
    RH_ScopedVMTInstall(DoBurstAndSoftGroundRatios, 0x6B6950, { .Reversed = false });
    RH_ScopedVMTInstall(SetUpWheelColModel, 0x6B67E0, { .Reversed = false });
    RH_ScopedVMTInstall(RemoveRefsToVehicle, 0x6B67B0);
    RH_ScopedVMTInstall(ProcessControlCollisionCheck, 0x6B6620);
    RH_ScopedVMTInstall(GetComponentWorldPosition, 0x6B5990);
    RH_ScopedVMTInstall(ProcessOpenDoor, 0x6B58D0);
}

// 0x6BF430
CBike::CBike(int32 modelIndex, eVehicleCreatedBy createdBy) : CVehicle(createdBy) {
    auto mi = CModelInfo::GetModelInfo(modelIndex)->AsVehicleModelInfoPtr();
    if (mi->m_nVehicleType == VEHICLE_TYPE_BIKE) {
        const auto& animationStyle = CAnimManager::GetAnimBlocks()[mi->GetAnimFileIndex()].GroupId;
        m_RideAnimData.AnimGroup = animationStyle;
        if (animationStyle < ANIM_GROUP_BIKES || animationStyle > ANIM_GROUP_WAYFARER) {
            m_RideAnimData.AnimGroup = ANIM_GROUP_BIKES;
        }
    }

    m_nVehicleSubType = VEHICLE_TYPE_BIKE;
    m_nVehicleType = VEHICLE_TYPE_BIKE;

    m_BlowUpTimer = 0.0f;
    m_nBrakesOn = false;
    nBikeFlags = 0;
    SetModelIndex(modelIndex);

    m_pHandlingData = gHandlingDataMgr.GetVehiclePointer(mi->m_nHandlingId);
    m_BikeHandling = gHandlingDataMgr.GetBikeHandlingPointer(mi->m_nHandlingId);
    m_nHandlingFlagsIntValue = m_pHandlingData->m_nHandlingFlags;
    m_pFlyingHandlingData = gHandlingDataMgr.GetFlyingPointer(static_cast<uint8>(mi->m_nHandlingId));
    m_fBrakeCount = 20.0f;
    mi->ChooseVehicleColour(m_nPrimaryColor, m_nSecondaryColor, m_nTertiaryColor, m_nQuaternaryColor, 1);
    m_fSwingArmLength = 0.0f;
    m_fForkYOffset = 0.0f;
    m_fForkZOffset = 0.0f;
    m_nFixLeftHand = false;
    m_nFixRightHand = false;
    m_fSteerAngleTan = std::tan(DegreesToRadians(mi->m_fBikeSteerAngle));
    m_fMass = m_pHandlingData->m_fMass;
    m_fTurnMass = m_pHandlingData->m_fTurnMass;
    m_vecCentreOfMass = m_pHandlingData->m_vecCentreOfMass;
    m_vecCentreOfMass.z = 0.1f;
    m_fAirResistance = GetDefaultAirResistance();
    m_fElasticity = 0.05f;
    m_fBuoyancyConstant = m_pHandlingData->m_fBuoyancyConstant;
    m_fSteerAngle = 0.0f;
    m_GasPedal = 0.0f;
    m_BrakePedal = 0.0f;
    m_Damager = nullptr;
    m_pWhoInstalledBombOnMe = nullptr;
    m_GasPedalAudioRevs = 0.0f;
    m_fTyreTemp = 1.0f;
    m_fBrakingSlide = 0.0f;
    m_PrevSpeed = 0.0f;

    for (auto i = 0; i < 2; ++i) {
        m_nWheelStatus[i] = 0;
        m_aWheelSkidmarkType[i] = eSkidmarkType::DEFAULT;
        m_bWheelBloody[i] = false;
        m_bMoreSkidMarks[i] = false;
        m_aWheelPitchAngles[i] = 0.0f;
        m_aWheelAngularVelocity[i] = 0.0f;
        m_aWheelSuspensionHeights[i] = 0.0f;
        m_aWheelOrigHeights[i] = 0.0f;
        m_WheelStates[i] = WHEEL_STATE_NORMAL;
    }

    for (auto i = 0; i < 4; ++i) {
        m_aWheelColPoints[i] = {};
        m_aWheelRatios[i] = 1.0f;
        m_aRatioHistory[i] = 0.0f;
        m_WheelCounts[i] = 0.0f;
        m_fSuspensionLength[i] = 0.0f;
        m_fLineLength[i] = 0.0f;
        m_aGroundPhysicalPtrs[i] = nullptr;
        m_aGroundOffsets[i] = CVector{};
    }

    m_nNoOfContactWheels = 0;
    m_NumDriveWheelsOnGround = 0;
    m_NumDriveWheelsOnGroundLastFrame = 0;
    m_fHeightAboveRoad = 0.0f;
    m_fExtraTractionMult = 1.0f;

    if (!mi->m_pColModel->m_pColData->m_pLines) {
        mi->m_pColModel->m_pColData->m_nNumLines = 4;
        mi->m_pColModel->m_pColData->m_pLines = static_cast<CColLine*>(CMemoryMgr::Malloc(4 * sizeof(CColLine)));
        mi->m_pColModel->m_pColData->m_pLines[1].m_vecStart.x = 99'999.99f; // todo: explain this
    }
    mi->m_pColModel->m_pColData->m_pLines[0].m_vecStart.z = 99'999.99f;
    CBike::SetupSuspensionLines();

    m_autoPilot.m_nTempAction = TEMPACT_NONE;
    m_autoPilot.SetCarMission(MISSION_NONE, 0);
    m_autoPilot.carCtrlFlags.bAvoidLevelTransitions = false;

    SetStatus(STATUS_SIMPLE);
    m_nNumPassengers = 0;
    vehicleFlags.bLowVehicle = false;
    vehicleFlags.bIsBig = false;
    vehicleFlags.bIsVan = false;

    m_bLeanMatrixCalculated = false;
    m_mLeanMatrix = *m_matrix;
    m_vecOldSpeedForPlayback = CVector{};
    m_vehicleAudio.Initialise(this);
}

// 0x6B57A0
CBike::~CBike() {
    m_vehicleAudio.Terminate();
}

// 0x6B5A00
void CBike::dmgDrawCarCollidingParticles(const CVector& position, float power, eWeaponType weaponType) {
    // NOP
}

// 0x6B5A10
bool CBike::DamageKnockOffRider(CVehicle* vehicle, float damageIntensity, uint16 pieceType, CEntity* damager, const CVector& collisionPos, const CVector& collisionImpactVelocity) {
    const auto driver    = vehicle->m_pDriver;
    const auto passenger = vehicle->m_apPassengers[0];

    // Impact force relative to the bike's mass
    auto force = damageIntensity / vehicle->m_fMass * 800.0f;

    // A skilled rider resists being knocked off (unless flagged to always come off)
    if (vehicle->GetStatus() != STATUS_PLAYER) {
        if (driver && driver->CantBeKnockedOffBike != CANT_BE_KNOCKED_OFF_ALWAYS_NORMAL) {
            force *= 1.0f - driver->GetBikeRidingSkill() * 0.6f;
        }
    } else {
        force *= 0.75f;
        if (driver) {
            force *= 1.0f - driver->GetBikeRidingSkill() * 0.5f;
        }
    }

    // Only an actual driver gets knocked off
    if (!driver || !driver->IsStateDriving() || force <= 10.0f) {
        return false;
    }

    // A ped already reacting to a hit isn't also knocked off (cops are exempt)
    if (const auto task = driver->GetIntelligence()->GetTaskManager().GetActiveTask()) {
        if (task->GetTaskType() == TASK_SIMPLE_BE_HIT && !driver->IsCop()) {
            return false;
        }
    }

    const auto impactFwdMag   = vehicle->GetForward().Dot(collisionImpactVelocity);
    const auto impactUpMag    = vehicle->GetUp().Dot(collisionImpactVelocity);
    const auto impactRightMag = vehicle->GetRight().Dot(collisionImpactVelocity);

    // Per-axis weighting of the impact
    auto fwdWeight = 0.6f;
    if (std::abs(impactFwdMag) > 0.85f) {
        const auto vertical = collisionImpactVelocity.z < 0.85f ? 0.0f : collisionImpactVelocity.z;
        fwdWeight = 7.0f * sq(vertical) + 0.6f;
    }
    if (vehicle->GetUp().z < 0.0f) { // bike lying on its side / upside down
        fwdWeight = 5.0f;
    }

    auto backWeight = 1.5f;
    auto upWeight   = 0.05f;
    if (vehicle->m_nModelIndex == MODEL_SANCHEZ) {
        fwdWeight *= 0.65f;
        upWeight  *= 0.75f;
    } else if (vehicle->IsSubQuad()) {
        backWeight = 3.0f;
        fwdWeight *= 0.65f;
        upWeight  *= 0.75f;
    }

    if (impactFwdMag > 0.0f) {
        fwdWeight *= 1.0f - driver->GetBikeRidingSkill() * 0.6f;
    }

    force *= std::abs(impactFwdMag) * fwdWeight
           + std::max(impactUpMag, 0.0f) * upWeight
           + std::abs(impactRightMag) * 0.45f
           - std::min(impactUpMag, 0.0f) * backWeight;

    // Don't knock the player off while they're on stairs
    if (driver->IsPlayer() && CCullZones::CamStairsForPlayer() && CCullZones::FindZoneWithStairsAttributeForPlayer()) {
        force = 0.0f;
    }

    // ALWAYS_HARD peds come off at a much lower force threshold
    if (force <= (driver->CantBeKnockedOffBike == CANT_BE_KNOCKED_OFF_ALWAYS_HARD ? 20.0f : 75.0f)) {
        return false;
    }

    // NEVER peds are never knocked off
    if (driver->CantBeKnockedOffBike == CANT_BE_KNOCKED_OFF_NEVER) {
        return false;
    }
    if (passenger && passenger->CantBeKnockedOffBike == CANT_BE_KNOCKED_OFF_NEVER) {
        return false;
    }

    // The driver (guaranteed present here) is thrown off, and so is the passenger, both reacting with the driver's facing
    const auto knockOffDir = (uint8)driver->GetLocalDirection(-CVector2D{ collisionImpactVelocity });

    driver->GetEventGroup().Add(CEventKnockOffBike{
        vehicle, vehicle->m_vecMoveSpeed, collisionImpactVelocity, damageIntensity, 0.05f * force, KNOCK_OFF_TYPE_SKIDBACKFRONT, knockOffDir, 0, nullptr, true, false
    });
    if (passenger) {
        passenger->GetEventGroup().Add(CEventKnockOffBike{
            vehicle, vehicle->m_vecMoveSpeed, collisionImpactVelocity, damageIntensity, 0.05f * force, KNOCK_OFF_TYPE_SKIDBACKFRONT, knockOffDir, 0, nullptr, false, false
        });
    }
    return true;
}

// dummy function
// 0x6B5F40
CPed* CBike::KnockOffRider(eWeaponType arg0, uint8 arg1, CPed* ped, bool arg3) {
    return ped;
}

// 0x6B5F50
void CBike::SetRemoveAnimFlags(CPed* ped) {
    ((void(__thiscall*)(CBike*, CPed*))0x6B5F50)(this, ped);
}

// 0x6B5F90
void CBike::ReduceHornCounter() {
    if (m_HornCounter)
        m_HornCounter -= 1;
}

// 0x6B5FB0
void CBike::ProcessBuoyancy() {
    CVector vecBuoyancyTurnPoint;
    CVector vecBuoyancyForce;
    if (!mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancyConstant, &vecBuoyancyTurnPoint, &vecBuoyancyForce)) {
        vehicleFlags.bIsDrowning = false;
        physicalFlags.bSubmergedInWater = false;
        physicalFlags.bTouchingWater = false;
        return;
    }

    physicalFlags.bTouchingWater = true;
    ApplyMoveForce(vecBuoyancyForce);
    ApplyTurnForce(vecBuoyancyForce, vecBuoyancyTurnPoint);

    auto fTimeStep = std::max(0.01F, CTimer::GetTimeStep());
    auto fUsedMass = m_fMass / 125.0F;
    auto fBuoyancyForceZ = vecBuoyancyForce.z / (fTimeStep * fUsedMass);

    if (fUsedMass > m_fBuoyancyConstant)
        fBuoyancyForceZ *= 1.05F * fUsedMass / m_fBuoyancyConstant;

    if (physicalFlags.bMakeMassTwiceAsBig)
        fBuoyancyForceZ *= 1.5F;

    auto fBuoyancyForceMult = std::max(0.5F, 1.0F - fBuoyancyForceZ / 20.0F);
    auto fSpeedMult = std::pow(fBuoyancyForceMult, CTimer::GetTimeStep());
    m_vecMoveSpeed *= fSpeedMult;
    m_vecTurnSpeed *= fSpeedMult;

    // 0x6B6443
    if (fBuoyancyForceZ > 0.8F || (fBuoyancyForceZ > 0.4F && IsAnyWheelNotMakingContactWithGround())) {
        vehicleFlags.bIsDrowning = true;
        physicalFlags.bSubmergedInWater = true;

        m_vecMoveSpeed.z = std::max(-0.1F, m_vecMoveSpeed.z);

        if (m_pDriver) {
            ProcessPedInVehicleBuoyancy(m_pDriver->AsPed(), true);
        }
        else {
            vehicleFlags.bEngineOn = false;
        }

        for (const auto passenger : GetPassengers()) {
            ProcessPedInVehicleBuoyancy(passenger, false);
        }
    }
    else {
        vehicleFlags.bIsDrowning = false;
        physicalFlags.bSubmergedInWater = false;
    }
}

inline void CBike::ProcessPedInVehicleBuoyancy(CPed* ped, bool bIsDriver) {
    if (!ped)
        return;

    ped->physicalFlags.bTouchingWater = true;
    if (!ped->IsPlayer() && bikeFlags.bWaterTight)
        return;

    if (ped->IsPlayer())
        ped->AsPlayer()->HandlePlayerBreath(true, 1.0F);

    if (IsAnyWheelMakingContactWithGround()) {
        if (!ped->IsPlayer()) {
            auto pedDamageResponseCalc = CPedDamageResponseCalculator(this, CTimer::GetTimeStep(), eWeaponType::WEAPON_DROWNING, PED_PIECE_TORSO, false);
            auto damageEvent = CEventDamage(this, CTimer::GetTimeInMS(), eWeaponType::WEAPON_DROWNING, PED_PIECE_TORSO, 0, false, true);
            if (damageEvent.AffectsPed(ped))
                pedDamageResponseCalc.ComputeDamageResponse(ped, damageEvent.m_damageResponse, true);
            else
                damageEvent.m_damageResponse.m_bDamageCalculated = true;

            ped->GetEventGroup().Add(&damageEvent, false);
        }
    } else {
        auto knockOffBikeEvent = CEventKnockOffBike(this, m_vecMoveSpeed, m_vecLastCollisionImpactVelocity, m_fDamageIntensity, 0.0F, KNOCK_OFF_TYPE_FALL, 0, 0, nullptr, bIsDriver, false);
        ped->GetEventGroup().Add(&knockOffBikeEvent);
        if (bIsDriver) {
            vehicleFlags.bEngineOn = false;
        }
    }
}

// 0x6BC930
bool CBike::ProcessAI(uint32& extraHandlingFlags) {
    return plugin::CallMethodAndReturn<bool, 0x6BC930, CBike*, uint32&>(this, extraHandlingFlags);
}

// 0x6BF400
void CBike::ProcessDrivingAnims(CPed* driver, bool blend) {
    if (m_bOffscreen && GetStatus() == STATUS_PLAYER)
        return;

    ProcessRiderAnims(driver, this, &m_RideAnimData, m_BikeHandling, 0);
}

// 0x6B7280
void CBike::ProcessRiderAnims(CPed* rider, CVehicle* vehicle, CRideAnimData* rideData, tBikeHandlingData* handling, int16 a5) {
    const auto isPlayer = rider->IsPlayer();

    CBike*       bike = nullptr;
    CAutomobile* quad = nullptr;
    int16        numContactWheels{};
    if (vehicle->IsSubBike()) {
        bike             = vehicle->AsBike();
        numContactWheels = bike->m_nNoOfContactWheels;
    } else if (vehicle->IsSubAutomobile()) {
        quad             = vehicle->AsAutomobile();
        numContactWheels = quad->m_nNumContactWheels;
    }

    const auto clump = rider->GetRpClump();
    auto       leanL = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_LEFT);
    auto       leanR = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_RIGHT);
    auto       still = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_STILL);

    CAnimBlendAssociation *leanFwd{}, *leanBack{}, *pushes{}, *driveBy{};
    if (isPlayer) {
        leanFwd  = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_FWD);
        leanBack = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_BACK);
        pushes   = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_PUSHES);
        driveBy  = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_DRIVEBYLHS);
        if (!driveBy) {
            driveBy = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_DRIVEBYRHS);
        }
        if (!driveBy) {
            driveBy = RpAnimBlendClumpGetAssociation(clump, ANIM_ID_BIKE_DRIVEBYFT);
        }
    }

    const auto fwdSpeed = DotProduct(vehicle->m_vecMoveSpeed, vehicle->GetForward());

    if (vehicle->IsBMX() && (pushes || driveBy)) {
        static_cast<CBmx*>(vehicle)->m_bIsFreewheeling = false;
    }

    const auto KnockOff = [&] {
        rider->GetEventGroup().Add(CEventKnockOffBike{ vehicle, vehicle->m_vecMoveSpeed, CVector{ 0.0f, 0.0f, 1.0f }, 0.0f, 0.0f, KNOCK_OFF_TYPE_NONE_1, 2, 0, nullptr, true, false });
        if (const auto passenger = vehicle->m_apPassengers[0]; passenger && passenger != rider) {
            passenger->GetEventGroup().Add(CEventKnockOffBike{ vehicle, vehicle->m_vecMoveSpeed, CVector{ 0.0f, 0.0f, 1.0f }, 0.0f, 0.0f, KNOCK_OFF_TYPE_NONE_1, 2, 0, nullptr, false, false });
        }
    };

    // Spinning too fast
    if (sq((rider->GetBikeRidingSkill() + 1.0f) * 0.3f) < vehicle->m_vecTurnSpeed.SquaredMagnitude()) {
        KnockOff();
    }

    const auto ShouldBlendIn = [](CAnimBlendAssociation* a) {
        return !a || a->m_BlendAmount < 1.0f && a->m_BlendDelta <= 0.0f;
    };

    float leanFwdTarget = 0.0f;
    if (!driveBy && std::abs(fwdSpeed) < 0.02f) {
        if (ShouldBlendIn(still)) {
            still = CAnimManager::BlendAnimation(clump, rideData->AnimGroup, ANIM_ID_BIKE_STILL, 2.0f);
        }
    } else if (fwdSpeed < 0.0f) {
        // Going backwards
        auto maxReverseSpeedMult = (rider->GetBikeRidingSkill() + 1.0f) * 3.5f;
        if (vehicle->IsQuad()) {
            maxReverseSpeedMult += maxReverseSpeedMult;
        }
        const auto& transmission = vehicle->m_pHandlingData->m_transmissionData;
        if (maxReverseSpeedMult * transmission.m_MaxReverseVelocity > fwdSpeed
            && (numContactWheels > 0 || vehicle->GetUp().z < -0.5f && CTimer::GetTimeInMS() - vehicle->m_nLastCollisionTime < 100)
        ) {
            KnockOff();
        } else if (vehicle->m_GasPedal < 0.0f && transmission.m_MaxReverseVelocity * 1.5f < fwdSpeed) {
            if (ShouldBlendIn(pushes)) {
                pushes = CAnimManager::BlendAnimation(clump, rideData->AnimGroup, ANIM_ID_BIKE_PUSHES, 4.0f);
            }
        } else {
            if (isPlayer && transmission.m_MaxReverseVelocity * 1.5f > fwdSpeed) {
                leanFwdTarget = -1.0f;
            }
            for (const auto a : { still, pushes }) {
                if (a && a->m_BlendDelta >= 0.0f) {
                    a->m_BlendDelta = -4.0f;
                }
            }
        }
    } else {
        for (const auto a : { still, pushes }) {
            if (a && a->m_BlendDelta >= 0.0f) {
                a->m_BlendDelta = -4.0f;
            }
        }
    }

    // What is left for the lean anims after the full body ones
    float blendLeft = 1.0f;
    const auto BlendOf = [](CAnimBlendAssociation* a) {
        return CTimer::GetTimeStepNonClipped() * 0.02f * a->m_BlendDelta + a->m_BlendAmount;
    };
    if (still) {
        blendLeft = 1.0f - std::min(BlendOf(still), 1.0f);
    }
    if (driveBy) {
        blendLeft -= std::min(BlendOf(driveBy), blendLeft);
    }
    if (pushes) {
        blendLeft -= std::min(BlendOf(pushes), blendLeft);
    }

    // Leaning left/right
    float leanRatio = rideData->LeanAngle / handling->m_fFullAnimLean;
    if (leanFwdTarget == -1.0f) {
        leanRatio = 0.0f;
    } else if (leanRatio > 1.0f) {
        leanRatio = 1.0f;
    } else if (leanRatio < -1.0f) {
        leanRatio = -1.0f;
    }
    {
        const auto t = std::pow(0.86f, CTimer::GetTimeStep());
        rideData->AnimLeanLeft = t * rideData->AnimLeanLeft + (1.0f - t) * leanRatio;
    }

    // Leaning forwards/backwards
    if (isPlayer && !vehicle->m_apPassengers[0]) {
        if (leanFwdTarget > -1.0f) {
            leanFwdTarget = rideData->LeanFwd;

            const auto& fwd = vehicle->GetForward();
            bool        nearWheelie = false;
            float       wheelieDiff{};
            if (bike) {
                bike->bikeFlags.bWheelieForCamera = false;
                const auto& wc = bike->m_WheelCounts;
                if (wc[0] == 0.0f && wc[1] == 0.0f && fwd.z > 0.0f && (wc[2] > 0.0f || wc[3] > 0.0f)) { // Wheelie
                    wheelieDiff = handling->m_fWheelieAng - fwd.z;
                    if (wheelieDiff < handling->m_fWheelieAng * 0.5f) {
                        bike->bikeFlags.bWheelieForCamera = true;
                    }
                    nearWheelie = true;
                } else if (wc[2] <= 0.0f && wc[3] <= 0.0f && fwd.z < 0.0f && (wc[0] > 0.0f || wc[1] > 0.0f)) { // Stoppie
                    if (handling->m_fStoppieAng * 0.6f < handling->m_fStoppieAng - fwd.z) {
                        bike->bikeFlags.bWheelieForCamera = true;
                    }
                }
            } else if (quad) {
                const auto& wc = quad->m_WheelCounts;
                if (wc[0] <= 0.0f && wc[1] <= 0.0f && fwd.z > 0.0f && (wc[2] > 0.0f || wc[3] > 0.0f)) {
                    wheelieDiff = handling->m_fWheelieAng - fwd.z;
                    nearWheelie = true;
                }
            }

            if (nearWheelie && wheelieDiff < 0.15f) {
                leanFwdTarget = std::max(leanFwdTarget, 0.25f);
            } else if (vehicle->m_BrakePedal > 0.5f && fwdSpeed > 0.01f) {
                leanFwdTarget = std::max(leanFwdTarget, 0.1f);
            } else if (vehicle->m_GasPedal > 0.5f && leanFwdTarget <= 0.0f && vehicle->m_pHandlingData->m_transmissionData.m_MaxFlatVelocity * 0.3f > fwdSpeed && leanFwdTarget >= -0.3f) {
                leanFwdTarget = -0.3f;
            }

            // Lean less forwards/backwards when leaning sideways
            const auto absLean = std::abs(leanRatio);
            if (absLean > 0.3f) {
                leanFwdTarget *= std::max(1.0f - (absLean - 0.3f) / (0.56f - 0.3f), 0.0f);
            }
        }
    } else {
        leanFwdTarget = 0.0f;
        if (bike) {
            bike->bikeFlags.bWheelieForCamera = false;
        }
    }

    if (isPlayer) {
        const auto t = std::pow(0.89f, CTimer::GetTimeStep());
        rideData->AnimLeanFwd = t * rideData->AnimLeanFwd + (1.0f - t) * leanFwdTarget;
    } else {
        rideData->AnimLeanFwd = 0.0f;
    }

    // Split the remaining blend between the two lean directions
    float leftBlend, fwdBlend;
    if (std::abs(rideData->AnimLeanLeft) > 0.56f || !isPlayer) {
        leftBlend = 1.0f;
        fwdBlend  = 0.0f;
    } else if (std::abs(rideData->AnimLeanFwd) > 0.56f) {
        leftBlend = 0.0f;
        fwdBlend  = 1.0f;
    } else {
        const auto mag = CVector2D{ rideData->AnimLeanLeft, rideData->AnimLeanFwd }.Magnitude();
        if (mag > 0.01f) {
            fwdBlend  = std::abs(rideData->AnimLeanFwd * (1.0f / mag));
            leftBlend = std::abs(1.0f / mag * rideData->AnimLeanLeft);
        } else {
            fwdBlend  = std::abs(rideData->AnimLeanFwd);
            leftBlend = std::abs(rideData->AnimLeanLeft);
        }
    }
    fwdBlend  *= blendLeft;
    leftBlend *= blendLeft;

    // Sets the anim to the given position, and blends out the opposite one
    const auto SetLeanAnim = [](CAnimBlendAssociation* a, CAnimBlendAssociation* opposite, float blend, float progress) {
        a->m_BlendAmount = blend;
        a->SetCurrentTime(a->m_BlendHier->GetTotalTime() * progress);
        a->m_Flags &= ~ANIMATION_IS_PLAYING;
        opposite->m_BlendAmount = 0.0f;
    };

    if (isPlayer) {
        if (!leanFwd) {
            leanFwd = CAnimManager::AddAnimation(clump, rideData->AnimGroup, ANIM_ID_BIKE_FWD);
        }
        if (!leanBack) {
            leanBack = CAnimManager::AddAnimation(clump, rideData->AnimGroup, ANIM_ID_BIKE_BACK);
        }
        if (rideData->AnimLeanFwd >= 0.0f) {
            SetLeanAnim(leanFwd, leanBack, fwdBlend, rideData->AnimLeanFwd);
        } else {
            SetLeanAnim(leanBack, leanFwd, fwdBlend, -rideData->AnimLeanFwd);
        }
    }

    if (!leanL) {
        leanL = CAnimManager::AddAnimation(clump, rideData->AnimGroup, ANIM_ID_BIKE_LEFT);
    }
    if (!leanR) {
        leanR = CAnimManager::AddAnimation(clump, rideData->AnimGroup, ANIM_ID_BIKE_RIGHT);
    }
    if (rideData->AnimLeanLeft >= 0.0f) {
        SetLeanAnim(leanR, leanL, leftBlend, rideData->AnimLeanLeft);
    } else {
        SetLeanAnim(leanL, leanR, leftBlend, -rideData->AnimLeanLeft);
    }

    // Shake the rider's head at speed
    if (fwdSpeed > 0.3f) {
        const auto q     = &rider->m_apBones[PED_NODE_HEAD]->KeyFrame->q;
        const auto shake = 6.0f * fwdSpeed;
        RtQuatRotate(q, &CPedIK::XaxisIK, CGeneral::GetRandomNumberInRange(-shake, shake), rwCOMBINEPRECONCAT);
        RtQuatRotate(q, &CPedIK::YaxisIK, CGeneral::GetRandomNumberInRange(-shake, shake), rwCOMBINEPRECONCAT);
        rider->bUpdateMatricesRequired = true;
    }
}

// 0x6BEB20
bool CBike::BurstTyre(uint8 tyreComponentId, bool bPhysicalEffect) {
    return plugin::CallMethodAndReturn<bool, 0x6BEB20, CBike*, uint8, bool>(this, tyreComponentId, bPhysicalEffect);
}

// 0x6BE310
void CBike::ProcessControlInputs(uint8 playerNum) {
    const auto  pad      = CPad::GetPad(playerNum);
    const auto  fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
    const auto& mouse    = CPad::NewMouseControllerState.m_AmountMoved;
    auto&       leanFwd  = m_RideAnimData.LeanFwd;

    vehicleFlags.bIsHandbrakeOn = pad->GetExitVehicle() || pad->GetHandBrake() != 0;

    // Steering and leaning
    const auto UseKeyboard = [&] {
        m_nLastControlInput = eControllerType::KEYBOARD;
        m_fRawSteerAngle += ((float)-pad->GetSteeringLeftRight() / 128.0f - m_fRawSteerAngle) * CTimer::GetTimeStep() * 0.2f;
        leanFwd          += ((float)-pad->GetSteeringUpDown() / 128.0f - leanFwd) * CTimer::GetTimeStep() * 0.2f;
    };
    const auto UseMouse = [&] {
        m_nLastControlInput = eControllerType::MOUSE;
        if (!pad->NewState.m_bVehicleMouseLook) {
            m_fRawSteerAngle += mouse.x * -0.0035f;
            leanFwd          += mouse.y * -0.0035f;
        }
        // Slowly return to the center
        if (std::abs(m_fRawSteerAngle) < 0.35f || pad->NewState.m_bVehicleMouseLook) {
            m_fRawSteerAngle *= std::pow(0.98f, CTimer::GetTimeStep());
        }
        if (std::abs(leanFwd) < 0.35f || pad->NewState.m_bVehicleMouseLook) {
            leanFwd *= std::pow(0.98f, CTimer::GetTimeStep());
        }
    };

    if (CCamera::m_bUseMouse3rdPerson && m_bEnableMouseSteering) {
        const auto noPadSteering = [&] { return !pad->GetSteeringLeftRight() && !pad->GetSteeringUpDown(); };
        if (mouse.x != 0.0f || mouse.y != 0.0f) {
            UseMouse();
        } else if (std::abs(m_fRawSteerAngle) > 0.0f && m_nLastControlInput == eControllerType::MOUSE && noPadSteering()) {
            UseMouse();
        } else if (!noPadSteering() || m_nLastControlInput != eControllerType::MOUSE) {
            UseKeyboard();
        }
    } else {
        UseKeyboard();
    }
    m_fRawSteerAngle = std::clamp(m_fRawSteerAngle, -1.0f, 1.0f);
    leanFwd          = std::clamp(leanFwd, -1.0f, 1.0f);

    // Gas and brake
    const auto input = (float)(pad->GetAccelerate() - pad->GetBrake()) * (1.0f / 255.0f);
    if (fwdSpeed >= 0.0f || -fwdSpeed < 0.01f) {
        if ((float)pad->GetAccelerate() > 150.0f && (float)pad->GetBrake() > 150.0f && !IsBMX()) { // Burnout
            m_GasPedal   = (float)pad->GetAccelerate() * (1.0f / 255.0f);
            m_nBrakesOn  = 1;
            m_BrakePedal = (float)pad->GetBrake() * (1.0f / 255.0f);
        } else {
            m_GasPedal   = input;
            m_BrakePedal = 0.0f;
        }
    } else if (input < 0.0f) { // Rolling backwards
        m_GasPedal   = input;
        m_BrakePedal = 0.0f;
    } else {
        m_GasPedal   = 0.0f;
        m_BrakePedal = input;
    }

    // Sign preserving square
    const auto steer = m_fRawSteerAngle < 0.0f ? -(m_fRawSteerAngle * m_fRawSteerAngle) : m_fRawSteerAngle * m_fRawSteerAngle;
    if (m_autoPilot.m_vehicleRecordingId < 0 || CVehicleRecording::bUseCarAI[m_autoPilot.m_vehicleRecordingId]) {
        m_fSteerAngle = DegreesToRadians(m_pHandlingData->m_fSteeringLock) * steer;
    }

    if (vehicleFlags.bComedyControls) {
        const auto time = CTimer::GetTimeInMS();
        if ((time & 0x3C00) < 0x3000) {
            m_GasPedal = 1.0f;
        }
        if ((uint8)(((time >> 10) + 6) & 0xF) < 12) {
            m_BrakePedal = 0.0f;
        }
        vehicleFlags.bIsHandbrakeOn = false;
        m_fSteerAngle += (CTimer::GetTimeInMS() & 0x800) ? 0.08f : -0.03f;
    }

    if (CPad::GetPad(0)->DisablePlayerControls && CGameLogic::SkipState != SKIP_IN_PROGRESS) {
        m_BrakePedal                = 1.0f;
        vehicleFlags.bIsHandbrakeOn = true;
        m_GasPedal                  = 0.0f;
        FindPlayerPed()->KeepAreaAroundPlayerClear();

        const auto speed = m_vecMoveSpeed.Magnitude();
        if (speed > 0.28f) {
            m_vecMoveSpeed *= 0.28f / speed;
        }
    }
}

// 0x6BDEA0
int32 CBike::ProcessEntityCollision(CEntity* entity, CColPoint* outColPoints) {
    if (GetStatus() != STATUS_SIMPLE) {
        vehicleFlags.bVehicleColProcessed = true;
    }

    const auto tcd = GetColData(),
               ocd = entity->GetColData();

#ifdef FIX_BUGS // Text search for `FIX_BUGS@CAutomobile::ProcessEntityCollision:1`
    if (!tcd || !ocd) {
        return 0;
    }
#endif

    if (physicalFlags.bSkipLineCol || physicalFlags.bProcessingShift || entity->GetIsTypePed()) {
        tcd->m_nNumLines = 0; // Later reset back to original value
    }

    const auto ogWheelRatios = m_aWheelRatios;

    auto numColPts = CCollision::ProcessColModels(
        GetMatrix(), *GetColModel(),
        entity->GetMatrix(), *entity->GetColModel(),
        *(std::array<CColPoint, 32>*)(outColPoints),
        m_aWheelColPoints.data(),
        m_aWheelRatios.data(),
        false
    );

    // Possibly add driver & entity collisions to `outColPoints`
    if (m_pDriver && m_nTestPedCollision) {
        const auto pcd = m_pDriver->GetColData();
        if (!pcd->m_nNumLines) {
            std::array<CColPoint, 32> pedCPs{};

            CMatrix driverMat = GetMatrix();
            driverMat.GetPosition() += GetDriverSeatDummyPositionWS();

            std::array<CColPoint, 32> pedEntityColPts{};
            const auto numPedEntityColPts = CCollision::ProcessColModels(
                driverMat, *m_pDriver->GetColModel(),
                entity->GetMatrix(), *entity->GetColModel(),
                pedEntityColPts,
                nullptr,
                nullptr,
                false
            );

            if (numPedEntityColPts) {
                if (m_nTestPedCollision == 1) {
                    m_nTestPedCollision = 0;
                } else {
                    for (auto i = 0; i < numPedEntityColPts && numColPts < 32; i++) {
                        const auto& pedEntityCP = pedCPs[i];
                        if (pedEntityCP.m_nPieceTypeA == PED_COL_SPHERE_LEG) {
                            continue;
                        }
                        outColPoints[numColPts++] = pedEntityCP;
                    }
                }
            }
        }
    }
    
    size_t numProcessedLines{};
    if (tcd->m_nNumLines) {
        // Process the real wheels
        for (auto i = 0; i < NUM_SUSP_LINES; i++) {
            const auto& cp = m_aWheelColPoints[i];

            const auto wheelColPtsTouchDist = m_aWheelRatios[i];
            if (wheelColPtsTouchDist >= 1.f || wheelColPtsTouchDist >= ogWheelRatios[i]) {
                continue;
            }

            numProcessedLines++;

            m_anCollisionLighting[i] = cp.m_nLightingB;
            m_nContactSurface = cp.m_nSurfaceTypeB;

            switch (entity->GetType()) {
            case ENTITY_TYPE_VEHICLE:
            case ENTITY_TYPE_OBJECT: {
                CEntity::ChangeEntityReference(m_aGroundPhysicalPtrs[i], entity->AsPhysical());

                m_aGroundOffsets[i] = cp.m_vecPoint - entity->GetPosition();
                if (entity->GetIsTypeVehicle()) {
                    m_anCollisionLighting[i] = entity->AsVehicle()->m_anCollisionLighting[i];
                }
                break;
            }
            case ENTITY_TYPE_BUILDING: {
                m_pEntityWeAreOn = entity;
                m_bTunnel = entity->m_bTunnel;
                m_bTunnelTransition = entity->m_bTunnelTransition;
                break;
            }
            }
        }
    } else {
        tcd->m_nNumLines = NUM_SUSP_LINES;
    }

    if (numColPts > 0 || numProcessedLines > 0) {
        AddCollisionRecord(entity);
        if (!entity->GetIsTypeBuilding()) {
            entity->AsPhysical()->AddCollisionRecord(this);
        }
        if (numColPts > 0) {
            if (   entity->GetIsTypeBuilding()
                || (entity->GetIsTypeObject() && entity->AsPhysical()->physicalFlags.bDisableCollisionForce)
            ) {
                SetHasHitWall(true);
            }
        }
    }

    return numColPts;
}

static inline auto& s_BikeTractionMult = StaticRef<float>(0xC1C818);
static inline auto& s_BikeWheelStates  = StaticRef<std::array<tWheelState, 2>>(0xC1C26C);
static inline auto& s_BikeWheelThrust  = StaticRef<float>(0xC1C27C);

// 0x6B9250
void CBike::ProcessControl() {
    const auto colData = GetColModel()->m_pColData;
    const auto mi      = GetVehicleModelInfo();

    uint32 extraHandlingFlags = 0;
    m_vehicleAudio.Service();

    vehicleFlags.bWarnedPeds        = false;
    m_bLeanMatrixCalculated         = false;
    m_nBrakesOn                     = 0;
    bikeFlags.bPlayerBoost          = false;
    vehicleFlags.bRestingOnPhysical = false;

    if (CReplay::Mode == MODE_PLAYBACK) {
        return;
    }

    ProcessCarAlarm();
    ActivateBombWhenEntered();
    UpdateClumpAlpha();

    if ((m_pDriver && m_pDriver->IsPlayer()) || (m_apPassengers[0] && m_apPassengers[0]->IsPlayer())) {
        if (m_nTestPedCollision == 1) {
            m_nTestPedCollision = 2;
        } else if (m_nTestPedCollision < 1) {
            m_nTestPedCollision = 1;
        }
    } else {
        m_nTestPedCollision = 0;
    }

    ProcessAI(extraHandlingFlags); // NOTE: Return value ignored

    if (GetStatus() == STATUS_SIMPLE) {
        return;
    }

    if (bikeFlags.bOnSideStand) {
        if (std::abs(GetRight().z) > 0.35f || std::abs(GetForward().z) > 0.5f) {
            bikeFlags.bOnSideStand = false;
        }
    }

    // 0x2 - Set by `ProcessAI` when there's someone riding the bike
    if (!(extraHandlingFlags & 0x2) && !bikeFlags.bGettingPickedUp && !bikeFlags.bOnSideStand) {
        m_vecCentreOfMass.x = m_pHandlingData->m_vecCentreOfMass.x;
        m_vecCentreOfMass.y = m_pHandlingData->m_vecCentreOfMass.y;
        m_vecCentreOfMass.z = m_BikeHandling->m_fNoPlayerCOMz;
    } else {
        // Dampen pitch and roll rotations (+wheelie/stoppie stabilization for the player)
        auto pitchDamp = 0.9995f; // 0x8D3238
        auto rollDamp  = 0.9f;    // 0x8D323C
        auto pitchMult = 1.0f;    // 0x8712D8
        const auto localTurnSpeed = GetMatrix().InverseTransformVector(m_vecTurnSpeed);

        if (GetStatus() == STATUS_PLAYER) {
            if (m_aWheelRatios[0] >= 1.0f && m_aWheelRatios[1] >= 1.0f) {
                // Wheelie (front wheel in the air)
                pitchMult = 100.0f; // 0x8712DC
                const auto skill = CStats::GetFatAndMuscleModifier(STAT_MOD_13) * 0.2f;
                if ((m_aWheelRatios[2] < 1.0f || m_aWheelRatios[3] < 1.0f) && GetForward().z > 0.0f) {
                    pitchDamp -= std::min(std::abs(m_BikeHandling->m_fWheelieAng - GetForward().z) * skill, 0.05f);
                } else {
                    pitchDamp = 0.98f; // 0x8712E0
                }
            } else if (m_WheelCounts[2] <= 0.0f && m_WheelCounts[3] <= 0.0f) {
                // Stoppie (rear wheel in the air)
                pitchMult = 100.0f; // 0x8712DC
                const auto maxStab = CStats::GetFatAndMuscleModifier(STAT_MOD_13) * 0.075f;
                const auto skill   = CStats::GetFatAndMuscleModifier(STAT_MOD_13) * 0.25f;
                if (GetForward().z < 0.0f) {
                    pitchDamp *= std::min(std::abs(m_BikeHandling->m_fStoppieAng - GetForward().z) * skill, maxStab) + 0.9f;
                }
            }
        }
        pitchDamp = pitchDamp / (1.0f + sq(localTurnSpeed.x) * pitchMult);
        rollDamp  = rollDamp / (1.0f + sq(localTurnSpeed.y) * 1000.0f); // 0x8712E4
        pitchDamp = std::pow(pitchDamp, CTimer::GetTimeStep());
        rollDamp  = std::pow(rollDamp, CTimer::GetTimeStep());

        const auto pitchChange = localTurnSpeed.x * pitchDamp - localTurnSpeed.x;
        const auto rollChange  = localTurnSpeed.y * rollDamp - localTurnSpeed.y;
        ApplyTurnForce(GetUp() * -1.0f * rollChange * m_fTurnMass, GetMatrix().TransformVector(m_vecCentreOfMass) + GetRight());
        ApplyTurnForce(GetUp() * pitchChange * m_fTurnMass, GetMatrix().TransformVector(m_vecCentreOfMass) + GetForward());

        if (GetStatus() != STATUS_PLAYER) {
            m_vecCentreOfMass = m_pHandlingData->m_vecCentreOfMass;
        }
    }

    bool skipPhysics = false;
    if (!m_bIsStuck && (GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED) && !bikeFlags.bGettingPickedUp) {
        bool isIdle = false;
        if (!vehicleFlags.bVehicleColProcessed && m_vecMoveSpeed == CVector{} && m_aRatioHistory[3] != 1.0f) { // NOTE: R* compares the same element 4 times
            isIdle = true;
        }

        auto forceLimit  = 0.003f;
        auto torqueLimit = 0.0009f;
        auto speedLimit  = 0.005f;
        if (GetStatus() == STATUS_WRECKED) {
            forceLimit  = 0.006f;
            torqueLimit = 0.0015f;
            speedLimit  = 0.015f;
        }

        m_vecForce  = (m_vecForce + m_vecMoveSpeed) / 2.0f;
        m_vecTorque = (m_vecTorque + m_vecTurnSpeed) / 2.0f;

        forceLimit *= CTimer::GetTimeStep();
        torqueLimit *= CTimer::GetTimeStep();
        if (sq(forceLimit) < m_vecForce.SquaredMagnitude() || sq(torqueLimit) < m_vecTorque.SquaredMagnitude() || m_fMovingSpeed >= speedLimit) {
            if (!isIdle) {
                m_nFakePhysics = 0;
                goto FAKE_PHYSICS_DONE;
            }
        }
        if (++m_nFakePhysics > 10 || isIdle) {
            // NOTE: Here R* calls a stub function (0x424100) with the position, it always returns `false`
            if (!isIdle || m_nFakePhysics > 10) {
                m_nFakePhysics = 10;
            }
            ResetMoveSpeed();
            ResetTurnSpeed();
            skipPhysics = true;
        }
    }
FAKE_PHYSICS_DONE:

    for (auto& physical : m_aGroundPhysicalPtrs) {
        if (physical) {
            vehicleFlags.bRestingOnPhysical = true;
            if (CWorld::bForceProcessControl && physical->m_bIsInSafePosition) { // NOTE: Not inverted like in `CAutomobile`
                m_bWasPostponed = true;
                return;
            }
        }
    }
    if (vehicleFlags.bRestingOnPhysical) {
        skipPhysics    = false;
        m_nFakePhysics = 0;
    }

    VehicleDamage(0.0f, (eVehicleCollisionComponent)0, nullptr, nullptr, nullptr, WEAPON_RAMMEDBYCAR);

    bool knockedOver = false; // [esp+0x27]
    if ((m_fDamageIntensity > 0.0f && std::abs(DotProduct(m_vecLastCollisionImpactVelocity, GetRight())) > 0.5f && m_vecMoveSpeed.SquaredMagnitude() < 0.1f)
        || bikeFlags.bGettingPickedUp
    ) {
        knockedOver = true;
    }

    if (skipPhysics) {
        SkipPhysics();
        vehicleFlags.bVehicleColProcessed = false;
        vehicleFlags.bAudioChangingGear   = false;

        if (bikeFlags.bOnSideStand) {
            if (m_RideAnimData.BarSteerAngle < DegreesToRadians(20.0f)) {
                m_RideAnimData.BarSteerAngle += CTimer::GetTimeStep() * DegreesToRadians(1.0f);
            }
            const auto t = std::pow(0.97f, CTimer::GetTimeStep());
            m_RideAnimData.DesiredLeanAngle = t * m_RideAnimData.DesiredLeanAngle - (std::asin(std::clamp(GetRight().z, -1.0f, 1.0f)) + DegreesToRadians(15.0f)) * (1.0f - t);
            m_RideAnimData.LeanAngle        = m_RideAnimData.DesiredLeanAngle;
        }
    } else {
    if (!vehicleFlags.bVehicleColProcessed) {
        ProcessControlCollisionCheck(true);
    }

    // Nobody's riding it, so steer it into the lean
    if (!(extraHandlingFlags & 0x2) && !bikeFlags.bGettingPickedUp && !bikeFlags.bOnSideStand) {
        if (GetRight().z >= 0.0f) {
            if (m_fSteerAngle < DegreesToRadians(25.0f)) {
                m_fSteerAngle += CTimer::GetTimeStep() * DegreesToRadians(0.5f);
            }
        } else if (m_fSteerAngle > -DegreesToRadians(25.0f)) {
            m_fSteerAngle -= CTimer::GetTimeStep() * DegreesToRadians(0.5f);
        }
    }

    // Player pushing off (Start of the pedalling anim) gives a boost
    const auto savedAirResistance = m_fAirResistance;
    if (GetStatus() == STATUS_PLAYER && m_pDriver) {
        const auto fwd = RpAnimBlendClumpGetAssociation(m_pDriver->GetRpClump(), ANIM_ID_BIKE_FWD);
        if (fwd && fwd->m_BlendAmount > 0.5f && fwd->m_CurrentTime > 0.06f && fwd->m_CurrentTime < 0.14f) {
            m_fAirResistance *= CCullZones::DoExtraAirResistanceForPlayer() ? 0.85f : 0.6f;
            if (m_GasPedal > 0.5f && DotProduct(m_vecMoveSpeed, GetForward()) > 0.25f) {
                ApplyMoveForce(GetForward() * (CTimer::GetTimeStep() * m_fMass * 0.0016f));
                bikeFlags.bPlayerBoost = true;
            }
        }
    }

    {
        const auto wasSubmerged = physicalFlags.bSubmergedInWater;
        CPhysical::ProcessControl();
        m_fAirResistance = savedAirResistance;
        ProcessBuoyancy();
        if (!wasSubmerged && physicalFlags.bSubmergedInWater) {
            if (m_pDriver && m_pDriver->IsPlayer()) {
                m_pDriver->AsPlayer()->ResetPlayerBreath();
            } else {
                for (auto i = 0; i < m_nMaxPassengers; i++) {
                    if (const auto passenger = m_apPassengers[i]; passenger && passenger->IsPlayer()) {
                        passenger->AsPlayer()->ResetPlayerBreath();
                    }
                }
            }
        }
    }

    for (auto i = 0; i < NUM_SUSP_LINES; i++) {
        const auto wheelRadius = 1.0f - m_fSuspensionLength[i] / m_fLineLength[i];
        m_aWheelRatios[i]      = (m_aWheelRatios[i] - wheelRadius) / (1.0f - wheelRadius);
    }

    std::array<CVector, NUM_SUSP_LINES> contactPoints;
    std::array<CVector, NUM_SUSP_LINES> contactSpeeds;
    std::array<CVector, NUM_SUSP_LINES> springDirs;
    std::array<float, NUM_SUSP_LINES>   springForces;

    for (auto i = 0; i < NUM_SUSP_LINES; i++) {
        if (m_aWheelRatios[i] < 1.0f) {
            contactPoints[i]  = m_aWheelColPoints[i].m_vecPoint - GetPosition();
            const auto& line = colData->m_pLines[i];
            springDirs[i]    = GetMatrix().TransformVector(line.m_vecEnd - line.m_vecStart);
            springDirs[i].Normalise();
        }
    }

    m_aWheelSkidmarkType = { eSkidmarkType::DEFAULT, eSkidmarkType::DEFAULT };
    m_bMoreSkidMarks     = { false, false };
    for (auto i = 0; i < NUM_SUSP_LINES; i++) {
        if (m_aWheelRatios[i] < 1.0f) {
            auto bias = m_pHandlingData->m_fSuspensionBiasBetweenFrontAndRear;
            if (i == 2 || i == 3) {
                bias = 1.0f - bias;
            }
            auto& cp = m_aWheelColPoints[i];
            if (cp.m_vecNormal.z > 0.35f) {
                ApplySpringCollisionAlt(m_pHandlingData->m_fSuspensionForceLevel, springDirs[i], contactPoints[i], m_aWheelRatios[i], bias, cp.m_vecNormal, springForces[i]);
            } else {
                ApplySpringCollision(m_pHandlingData->m_fSuspensionForceLevel, springDirs[i], contactPoints[i], m_aWheelRatios[i], bias, springForces[i]);
            }
            const auto wheel = i >= 2 ? 1 : 0;
            m_aWheelSkidmarkType[wheel] = static_cast<eSkidmarkType>(g_surfaceInfos.GetSkidmarkType(cp.m_nSurfaceTypeB));
            if (m_aWheelSkidmarkType[wheel] == eSkidmarkType::MUDDY) {
                m_bMoreSkidMarks[wheel] = true;
            }
        } else {
            contactPoints[i] = GetMatrix().TransformVector(colData->m_pLines[i].m_vecEnd);
        }
    }

    const auto CalculateContactSpeeds = [&] {
        for (auto i = 0; i < NUM_SUSP_LINES; i++) {
            contactSpeeds[i] = GetSpeed(contactPoints[i]);
            if (const auto physical = m_aGroundPhysicalPtrs[i]) {
                contactSpeeds[i] -= physical->GetSpeed(m_aGroundOffsets[i]);
            }
        }
    };
    CalculateContactSpeeds();

    // Use the ground's normal as the spring direction if it isn't too steep
    const auto UseGroundNormalAsSpringDir = [&](int32 a, int32 b) {
        if (m_aWheelRatios[a] < 1.0f || m_aWheelRatios[b] < 1.0f) {
            for (const auto [i, other] : { std::pair{ a, b }, std::pair{ b, a } }) {
                const auto normal = m_aWheelRatios[i] < 1.0f ? m_aWheelColPoints[i].m_vecNormal : m_aWheelColPoints[other].m_vecNormal;
                if (normal.z > 0.35f) {
                    springDirs[i] = -normal;
                }
            }
        }
    };
    UseGroundNormalAsSpringDir(0, 1);
    UseGroundNormalAsSpringDir(2, 3);

    for (auto i = 0; i < NUM_SUSP_LINES; i++) {
        if (m_aWheelRatios[i] < 1.0f) {
            ApplySpringDampening(m_pHandlingData->m_fSuspensionDampingLevel, springForces[i], springDirs[i], contactPoints[i], contactSpeeds[i]);
        }
    }
    CalculateContactSpeeds();

    auto fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
    const auto driveAcceleration = m_pHandlingData->GetTransmission().CalculateDriveAcceleration(
        m_GasPedal,
        m_nCurrentGear,
        m_fGearChangeCount,
        fwdSpeed,
        nullptr,
        nullptr,
        m_NumDriveWheelsOnGround,
        CCheat::IsActive(CHEAT_PERFECT_HANDLING) ? CHEAT_HANDLING_PERFECT : CHEAT_HANDLING_NONE
    ) / m_fVelocityFrequency;
    auto brake = m_pHandlingData->m_fBrakeDeceleration * m_BrakePedal * CTimer::GetTimeStep();

    float frontBrakeBias, rearBrakeBias, frontTractionBias, rearTractionBias;
    if (GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_REMOTE_CONTROLLED && m_pHandlingData->m_bNpcNeutralHandl) {
        frontBrakeBias    = 1.0f;
        rearBrakeBias     = 1.0f;
        frontTractionBias = 1.0f;
        rearTractionBias  = 1.0f;
    } else {
        frontBrakeBias    = m_pHandlingData->m_fBrakeBias * 2.0f;
        rearBrakeBias     = (1.0f - m_pHandlingData->m_fBrakeBias) * 2.0f;
        frontTractionBias = m_pHandlingData->m_fTractionBias * 2.0f;
        rearTractionBias  = 2.0f - frontTractionBias;
    }

    m_NumDriveWheelsOnGroundLastFrame = m_NumDriveWheelsOnGround;
    m_nNoOfContactWheels              = 0;
    m_NumDriveWheelsOnGround          = 0;
    for (uint16 i = 0; i < NUM_SUSP_LINES; i++) {
        if (m_aWheelRatios[i] < 1.0f) {
            m_WheelCounts[i] = 4.0f;
        } else {
            m_WheelCounts[i] = std::max(0.0f, m_WheelCounts[i] - CTimer::GetTimeStep());
            if (m_WheelCounts[i] <= 0.0f) {
                continue;
            }
        }
        m_nNoOfContactWheels++;
        if (i == 2 || i == 3) {
            m_NumDriveWheelsOnGround = 1;
        }
        if (m_nNoOfContactWheels == 1) {
            m_vecAveGroundNormal = m_aWheelColPoints[i].m_vecNormal;
        } else {
            m_vecAveGroundNormal += m_aWheelColPoints[i].m_vecNormal;
        }
    }
    if (m_nNoOfContactWheels > 0) {
        m_vecAveGroundNormal *= 1.0f / (float)m_nNoOfContactWheels;
        if (DotProduct(GetUp(), m_vecAveGroundNormal) < -0.5f) {
            m_vecAveGroundNormal *= -1.0f;
        }
    } else {
        m_vecAveGroundNormal = CVector{ 0.0f, 0.0f, 1.0f };
    }

    // Wheel positions (Use the more compressed line of each wheel)
    const auto frontIdx = m_aWheelRatios[0] < m_aWheelRatios[1] ? 0 : 1;
    const auto rearIdx  = m_aWheelRatios[2] < m_aWheelRatios[3] ? 2 : 3;
    const auto frontWheelPos = GetMatrix().TransformVector(CVector{
        0.0f,
        colData->m_pLines[0].m_vecStart.y,
        colData->m_pLines[0].m_vecStart.z - m_aWheelRatios[frontIdx] * m_fSuspensionLength[0] - mi->m_fWheelSizeFront * 0.5f
    });
    const auto rearWheelPos = GetMatrix().TransformVector(CVector{
        0.0f,
        colData->m_pLines[3].m_vecStart.y, // NOTE: R* uses line 3's y but line 2's z
        colData->m_pLines[2].m_vecStart.z - m_aWheelRatios[rearIdx] * m_fSuspensionLength[2] - mi->m_fWheelSizeRear * 0.5f
    });

    const auto traction = m_pHandlingData->m_fTractionMultiplier * m_fExtraTractionMult * s_BikeTractionMult * 0.25f;

    // Handlebar steering angle
    if (GetStatus() != STATUS_PLAYER && bikeFlags.bOnSideStand && !bikeFlags.bGettingPickedUp) {
        if (m_RideAnimData.BarSteerAngle < DegreesToRadians(20.0f)) {
            m_RideAnimData.BarSteerAngle += CTimer::GetTimeStep() * DegreesToRadians(1.5f);
        }
    } else if (std::abs(m_vecMoveSpeed.x) < 0.01f && std::abs(m_vecMoveSpeed.y) < 0.01f && m_fSteerAngle == 0.0f) {
        m_RideAnimData.BarSteerAngle *= std::pow(0.96f, CTimer::GetTimeStep());
    } else {
        auto steerMult = 1.0f;
        if (fwdSpeed > 0.01f && (m_WheelCounts[0] > 0.0f || m_WheelCounts[1] > 0.0f) && GetStatus() == STATUS_PLAYER) {
            CColPoint wheelColPoint{};
            wheelColPoint.m_nSurfaceTypeA = SURFACE_WHEELBASE;
            wheelColPoint.m_nSurfaceTypeB = SURFACE_TARMAC;
            auto grip = g_surfaceInfos.GetAdhesiveLimit(wheelColPoint) * m_BikeHandling->m_fSpeedSteer * traction * 4.0f;
            switch (g_surfaceInfos.GetAdhesionGroup(m_aWheelColPoints[rearIdx].m_nSurfaceTypeB)) {
            case ADHESION_GROUP_LOOSE:
            case ADHESION_GROUP_SAND:
                grip *= m_BikeHandling->m_fSlipSteer;
                break;
            }
            steerMult = std::asin(std::min(1.0f, grip / sq(fwdSpeed))) / DegreesToRadians(m_pHandlingData->m_fSteeringLock);
            if ((m_fSteerAngle < 0.0f && m_RideAnimData.LeanAngle < 0.0f) || (m_fSteerAngle > 0.0f && m_RideAnimData.LeanAngle > 0.0f)) {
                steerMult *= 2.0f;
            }
            steerMult = std::min(1.0f, steerMult);
        }
        if (GetStatus() != STATUS_PLAYER) {
            steerMult = 1.0f;
        }
        m_RideAnimData.BarSteerAngle = steerMult * m_fSteerAngle;
    }

    const auto oldMoveSpeed = m_vecMoveSpeed;

    const auto GetDestabTraction = [this](const CColPoint& cp, float def) {
        if (m_fBrakingSlide > 0.0f) {
            switch (g_surfaceInfos.GetAdhesionGroup(cp.m_nSurfaceTypeB)) {
            case ADHESION_GROUP_HARD:
            case ADHESION_GROUP_LOOSE:
                return 0.9f; // 0x8712F8
            case ADHESION_GROUP_ROAD:
                return 0.7f; // 0x8712F4
            }
        }
        return def;
    };

    const auto GetContactSpeed = [this](const CVector& point, int32 idx) {
        auto speed = GetSpeed(point);
        if (const auto physical = m_aGroundPhysicalPtrs[idx]) {
            speed -= physical->GetSpeed(m_aGroundOffsets[idx]);
        }
        return speed;
    };

    const auto ProcessFrontWheel = [&](bool isRearFirst) {
        if (m_WheelCounts[0] <= 0.0f && m_WheelCounts[1] <= 0.0f) {
            // In the air
            m_aWheelAngularVelocity[0] *= 0.95f;
            m_aWheelPitchAngles[0]     += isRearFirst ? m_aWheelAngularVelocity[0] * CTimer::GetTimeStep() : m_aWheelAngularVelocity[0]; // NOTE: R* doesn't use the time step in the default path
            return;
        }
        auto& cp = m_aWheelColPoints[frontIdx];

        auto wheelFwd = GetMatrix().TransformVector(CVector{ -std::sin(m_RideAnimData.BarSteerAngle), std::cos(m_RideAnimData.BarSteerAngle), 0.0f });
        wheelFwd -= cp.m_vecNormal * DotProduct(wheelFwd, cp.m_vecNormal);
        wheelFwd.Normalise();
        auto wheelRight = CrossProduct(wheelFwd, cp.m_vecNormal);
        wheelRight.Normalise();
        if (!isRearFirst && knockedOver) {
            wheelRight.z = 0.0f;
        }

        s_BikeWheelThrust  = 0.0f;
        cp.m_nSurfaceTypeA = SURFACE_WHEELBASE;
        auto adhesion      = g_surfaceInfos.GetAdhesiveLimit(cp) * traction;
        const auto destab  = GetDestabTraction(cp, 1.0f);
        if (GetStatus() == STATUS_PLAYER) {
            adhesion *= g_surfaceInfos.GetWetMultiplier(cp.m_nSurfaceTypeB);
        }
        if (m_nWheelStatus[0] == WHEEL_STATUS_BURST) {
            adhesion *= 0.4f;
        }
        s_BikeWheelStates[0] = m_WheelStates[0];

        auto contactSpeed = GetContactSpeed(frontWheelPos, frontIdx);
        ProcessBikeWheel(
            wheelFwd,
            wheelRight,
            contactSpeed,
            const_cast<CVector&>(frontWheelPos),
            2,
            s_BikeWheelThrust,
            brake * frontBrakeBias,
            adhesion * frontTractionBias,
            destab,
            0,
            m_aWheelAngularVelocity[0],
            s_BikeWheelStates[0],
            BIKE_WHEEL_F_STD,
            m_nWheelStatus[0]
        );
        if ((extraHandlingFlags & 0x4) && (s_BikeWheelStates[0] == WHEEL_STATE_SPINNING || s_BikeWheelStates[0] == WHEEL_STATE_SKIDDING)) {
            s_BikeWheelStates[0] = WHEEL_STATE_NORMAL;
        }
    };

    const auto ProcessRearWheel = [&] {
        if (m_WheelCounts[2] <= 0.0f && m_WheelCounts[3] <= 0.0f) {
            // In the air
            if (vehicleFlags.bIsHandbrakeOn) {
                m_aWheelAngularVelocity[1] = 0.0f;
            } else if (driveAcceleration != 0.0f) {
                if (driveAcceleration > 0.0f) {
                    if (m_aWheelAngularVelocity[1] < 1.0f) {
                        m_aWheelAngularVelocity[1] -= 0.1f;
                    }
                } else if (m_aWheelAngularVelocity[1] > -1.0f) {
                    m_aWheelAngularVelocity[1] += 0.05f;
                }
            }
            m_aWheelPitchAngles[1] += CTimer::GetTimeStep() * m_aWheelAngularVelocity[1];
            return;
        }
        auto& cp = m_aWheelColPoints[rearIdx];

        auto rearBrake    = brake;
        auto rearTraction = traction;

        auto wheelFwd = GetForward();
        wheelFwd -= cp.m_vecNormal * DotProduct(wheelFwd, cp.m_vecNormal);
        wheelFwd.Normalise();
        auto wheelRight = CrossProduct(wheelFwd, cp.m_vecNormal);
        wheelRight.Normalise();
        if (knockedOver) {
            wheelRight.z = 0.0f;
        }

        if (vehicleFlags.bIsHandbrakeOn) {
            rearBrake   = 20000.0f;
            m_fTyreTemp = 1.0f;
        } else if (m_nBrakesOn) {
            // NOTE: R* passes the contact point as the force and the force as the point
            ApplyTurnForce(contactPoints[2], GetRight() * (m_fSteerAngle * m_fTurnMass * -0.0007f) * CTimer::GetTimeStep());
        } else if (m_fTyreTemp < 1.0f && m_GasPedal > 0.75f) {
            rearTraction *= m_fTyreTemp;
            ApplyTurnForce(contactPoints[2], GetRight() * ((1.0f - m_fTyreTemp) * m_fSteerAngle * m_fTurnMass * -0.0007f) * CTimer::GetTimeStep());
        }

        if (s_BikeWheelThrust > 0.0f && brake > 0.0f) {
            brake = 0.0f;
        }
        s_BikeWheelThrust = driveAcceleration;

        cp.m_nSurfaceTypeA = SURFACE_WHEELBASE;
        auto adhesion      = g_surfaceInfos.GetAdhesiveLimit(cp) * rearTraction;
        const auto destab  = GetDestabTraction(cp, 1.0f);
        if (GetStatus() == STATUS_PLAYER) {
            adhesion *= g_surfaceInfos.GetWetMultiplier(cp.m_nSurfaceTypeB);
        }
        if (m_nWheelStatus[1] == WHEEL_STATUS_BURST) {
            adhesion *= 0.4f;
        }
        s_BikeWheelStates[1] = m_WheelStates[1];

        auto contactSpeed = GetContactSpeed(rearWheelPos, rearIdx);
        ProcessBikeWheel(
            wheelFwd,
            wheelRight,
            contactSpeed,
            const_cast<CVector&>(rearWheelPos),
            2,
            s_BikeWheelThrust,
            rearBrake * rearBrakeBias,
            adhesion * rearTractionBias,
            destab,
            1,
            m_aWheelAngularVelocity[1],
            s_BikeWheelStates[1],
            BIKE_WHEEL_R_STD,
            m_nWheelStatus[1]
        );
        if ((extraHandlingFlags & 0x4) && (s_BikeWheelStates[1] == WHEEL_STATE_SPINNING || s_BikeWheelStates[1] == WHEEL_STATE_SKIDDING)) {
            s_BikeWheelStates[1] = WHEEL_STATE_NORMAL;
        }
    };

    const auto processRearFirst = m_pHandlingData->m_bProcRearwheelFirst;
    if (!processRearFirst) {
        ProcessFrontWheel(false);
    }
    ProcessRearWheel();
    if (m_nBrakesOn && m_WheelStates[1] == WHEEL_STATE_SPINNING) {
        m_fTyreTemp = std::max(0.0f, m_fTyreTemp - CTimer::GetTimeStep() * 0.002f);
    } else if (m_fTyreTemp < 1.0f) {
        m_fTyreTemp += CTimer::GetTimeStep() * 0.005f;
    }
    if (processRearFirst) {
        ProcessFrontWheel(true);
    }
    m_aGroundPhysicalPtrs = {};

    // Lean
    auto stillAnimLean = 0.0f;
    if (m_pDriver) {
        if (const auto still = RpAnimBlendClumpGetAssociation(m_pDriver->GetRpClump(), ANIM_ID_BIKE_STILL)) {
            stillAnimLean = still->m_BlendAmount * DegreesToRadians(10.0f);
        }
    }
    if (knockedOver) {
        m_vecAveGroundNormal = CVector{ 0.0f, 0.0f, 1.0f };
        auto right = CrossProduct(GetForward(), m_vecAveGroundNormal);
        right.Normalise();
        m_vecAveGroundNormal = CrossProduct(right, GetForward());
        m_vecAveGroundNormal.Normalise();
    }
    if (!(extraHandlingFlags & 0x2) && !bikeFlags.bGettingPickedUp) {
        if (bikeFlags.bOnSideStand) {
            const auto t = std::pow(0.97f, CTimer::GetTimeStep());
            m_RideAnimData.DesiredLeanAngle = t * m_RideAnimData.DesiredLeanAngle - (std::asin(GetRight().z) + stillAnimLean + DegreesToRadians(15.0f)) * (1.0f - t);
        } else {
            m_RideAnimData.DesiredLeanAngle *= std::pow(0.95f, CTimer::GetTimeStep());
        }
    } else {
        m_vecGroundRight = CrossProduct(GetForward(), m_vecAveGroundNormal);
        m_vecGroundRight.Normalise();

        float latAccel;
        if (m_pAttachedTo) {
            latAccel = 0.0f;
        } else if (m_nNoOfContactWheels == 0) {
            latAccel = m_fSteerAngle / DegreesToRadians(m_pHandlingData->m_fSteeringLock) * CTimer::GetTimeStep() * -0.004f;
        } else {
            CVector speedChange;
            if (physicalFlags.bDisableCollisionForce) {
                speedChange              = oldMoveSpeed - m_vecOldSpeedForPlayback;
                m_vecOldSpeedForPlayback = oldMoveSpeed;
            } else {
                speedChange = m_vecMoveSpeed - oldMoveSpeed;
            }
            latAccel = DotProduct(speedChange, m_vecGroundRight);
        }

        auto leanSin = latAccel / (std::max(0.01f, CTimer::GetTimeStep()) * GAME_GRAVITY);
        const auto maxLean = m_nWheelStatus[0] == WHEEL_STATUS_BURST
            ? m_BikeHandling->m_fMaxLean * 0.4f
            : m_BikeHandling->m_fMaxLean;
        leanSin = std::clamp(leanSin, -maxLean, maxLean);

        const auto t = std::pow(m_BikeHandling->m_fDesLean, CTimer::GetTimeStep());
        m_RideAnimData.DesiredLeanAngle = (std::asin(leanSin) - stillAnimLean) * (1.0f - t) + t * m_RideAnimData.DesiredLeanAngle;
    }
    m_RideAnimData.LeanAngle = m_RideAnimData.DesiredLeanAngle;

    m_WheelStates = s_BikeWheelStates;
    if (m_GasPedal < 0.0f && m_WheelStates[1] == WHEEL_STATE_SPINNING) {
        m_WheelStates[1] = WHEEL_STATE_NORMAL;
    }

    if (GetStatus() == STATUS_PLAYER) {
        ProcessSirenAndHorn(true);
    } else if (m_HornCounter > 0) {
        m_HornCounter--;
    }
    } // skipPhysics

    // Fire
    if (m_fHealth < 250.0f && GetStatus() != STATUS_WRECKED) {
        if (!IsSubBMX() && !m_pFireParticle) {
            if (const auto mat = GetModellingMatrix()) {
                m_pFireParticle = g_fxMan.CreateFxSystem("fire_bike", mi->GetModelDummyPosition(DUMMY_ENGINE), mat, false);
                if (m_pFireParticle) {
                    m_pFireParticle->Play();
                    GetEventGlobalGroup()->Add(CEventVehicleOnFire{ this });
                }
            }
        }
        m_BlowUpTimer += (float)(uint32)(CTimer::GetTimeStep() * 0.02f * 1000.0f);
        if (m_BlowUpTimer > 5000.0f) {
            BlowUpCar(m_Damager, false);
        }
    } else {
        m_BlowUpTimer = 0.0f;
        if (m_pFireParticle) {
            m_pFireParticle->Kill();
            m_pFireParticle = nullptr;
        }
    }
    ProcessDelayedExplosion();

    // Pad shake
    {
        const auto speedSq    = m_vecMoveSpeed.SquaredMagnitude();
        auto suspensionShake  = 0.0f;
        auto roughnessShake   = 0.0f;
        for (auto i = 0; i < NUM_SUSP_LINES; i++) {
            const auto change = m_aRatioHistory[i] - m_aWheelRatios[i];
            if (change > 0.3f && (i == 0 || i == 2) && speedSq > 0.04f && (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS)) {
                suspensionShake = std::max(suspensionShake, change);
            }
            if (m_aWheelRatios[i] < 1.0f && GetStatus() == STATUS_PLAYER) {
                roughnessShake = std::max(roughnessShake, (float)g_surfaceInfos.GetRoughness(m_aWheelColPoints[i].m_nSurfaceTypeB) * 0.1f);
            }
            m_aRatioHistory[i] = m_aWheelRatios[i];
            m_aWheelRatios[i]  = 1.0f;
        }

        if ((CTimer::GetTimeInMS() & 2047) > 800) {
            if (roughnessShake >= 0.29f) {
                suspensionShake = 0.0f;
            }
            roughnessShake = 0.0f;
        }

        if ((suspensionShake > 0.0f || roughnessShake > 0.0f) && GetStatus() == STATUS_PLAYER && speedSq > 0.01f) {
            const auto speed = std::sqrt(speedSq);
            if (suspensionShake > 0.0f) {
                const auto freq = (uint8)std::min(speed / m_fMass * suspensionShake * 400000.0f + 100.0f, 250.0f);
                CPad::GetPad(0)->StartShake((int16)(CTimer::GetTimeStep() * 20000.0f / (float)freq), freq, 0);
            } else {
                const auto freq = (uint8)std::min(speed / m_fMass * roughnessShake * 400000.0f + 40.0f, 150.0f);
                CPad::GetPad(0)->StartShake((int16)(CTimer::GetTimeStep() * 5000.0f / (float)freq), freq, 0);
            }
        }
    }

    vehicleFlags.bVehicleColProcessed = false;
    vehicleFlags.bAudioChangingGear   = false;
    if (!vehicleFlags.bWarnedPeds) {
        CCarCtrl::ScanForPedDanger(this);
    }

    if (physicalFlags.bDisableCollisionForce && physicalFlags.bCollidable) {
        ResetMoveSpeed();
        ResetTurnSpeed();
        ResetFrictionMoveSpeed();
        ResetFrictionTurnSpeed();
    } else if (!skipPhysics
        && (m_GasPedal == 0.0f || GetStatus() == STATUS_WRECKED)
        && std::abs(m_vecMoveSpeed.x) < 0.005f
        && std::abs(m_vecMoveSpeed.y) < 0.005f
        && std::abs(m_vecMoveSpeed.z) < 0.005f
        && !(m_fDamageIntensity > 0.0f && m_pDamageEntity == FindPlayerPed())
    ) {
        ResetMoveSpeed();
        m_vecTurnSpeed.z = 0.0f;
    }

    if (!(extraHandlingFlags & 0x2) && !bikeFlags.bGettingPickedUp && !bikeFlags.bOnSideStand) {
        return;
    }

    // Keep upright
    const auto comWorld = GetMatrix().TransformVector(m_vecCentreOfMass);
    {
        const auto uprightness = std::clamp(DotProduct(GetRight(), m_vecAveGroundNormal), -1.0f, 1.0f);
        const auto point       = comWorld + GetRight();
        if (extraHandlingFlags & 0x2) {
            ApplyTurnForce(GetUp() * (uprightness * m_fTurnMass * -0.07f) * CTimer::GetTimeStep(), point);
            bikeFlags.bOnSideStand = false;
        } else {
            ApplyTurnForce(GetUp() * (uprightness * m_fTurnMass * -0.1f) * CTimer::GetTimeStep(), point);
        }
    }

    if (GetStatus() != STATUS_PLAYER) {
        return;
    }

    const auto GetStabilisation = [](float diff, float lo, float hi, float loOffset, float hiOffset) {
        if (diff > hi) {
            return std::max(0.0f, hiOffset - diff);
        }
        if (diff < lo) {
            return std::min(0.0f, loOffset - diff);
        }
        return diff;
    };

    if (m_WheelCounts[0] <= 0.0f && m_WheelCounts[1] <= 0.0f && GetForward().z > 0.0f && (m_WheelCounts[2] > 0.0f || m_WheelCounts[3] > 0.0f)) {
        // Wheelie
        const auto diff = GetStabilisation(m_BikeHandling->m_fWheelieAng - GetForward().z, -0.08f, 0.15f, -0.14f, 0.3f);
        const auto stab = diff * m_BikeHandling->m_fWheelieStabMult * std::min(m_vecMoveSpeed.Magnitude(), 0.1f);
        const auto k    = CStats::GetFatAndMuscleModifier(STAT_MOD_12) * stab;
        ApplyTurnForce(GetUp() * (k * m_fTurnMass * CTimer::GetTimeStep() * 0.5f), comWorld + GetForward());
        ApplyTurnForce(GetRight() * (m_BikeHandling->m_fWheelieSteer * m_RideAnimData.BarSteerAngle * m_fTurnMass * CTimer::GetTimeStep() * 0.5f), comWorld + GetForward());

        const auto speed = m_vecMoveSpeed.Magnitude();
        ApplyMoveForce(GetRight() * (speed * m_fMass * m_BikeHandling->m_fWheelieSteer * m_RideAnimData.BarSteerAngle * CTimer::GetTimeStep() * 0.01f) * m_vecMoveSpeed.Magnitude());
        m_RideAnimData.LeanAngle += CTimer::GetTimeStep() * m_RideAnimData.BarSteerAngle * -0.1f; // 0x8D3284
    } else if (m_WheelCounts[2] <= 0.0f && m_WheelCounts[3] <= 0.0f && GetForward().z < 0.0f && (m_WheelCounts[0] > 0.0f || m_WheelCounts[1] > 0.0f)) {
        // Stoppie
        const auto diff = GetStabilisation(m_BikeHandling->m_fStoppieAng - GetForward().z, -0.15f, 0.15f, -0.3f, 0.3f);
        const auto stab = diff * m_BikeHandling->m_fStoppieStabMult * std::min(m_vecMoveSpeed.Magnitude(), 0.1f);
        const auto k    = CStats::GetFatAndMuscleModifier(STAT_MOD_12) * stab;
        ApplyTurnForce(GetUp() * (k * m_fTurnMass * CTimer::GetTimeStep() * 0.5f), comWorld + GetForward());

        const auto sideSpeed = DotProduct(m_vecMoveSpeed, GetRight()) * m_fTurnMass * CTimer::GetTimeStep() * 0.05f; // 0x8D3280
        auto       dir       = CrossProduct(CVector{ 0.0f, 0.0f, 1.0f }, GetRight());
        dir.Normalise();
        ApplyTurnForce(GetRight() * -sideSpeed, -dir);
    }
}

// 0x6B6740
void CBike::ResetSuspension() {
    ((void(__thiscall*)(CBike*))0x6B6740)(this);
}

// 0x6B6790
bool CBike::GetAllWheelsOffGround() const {
    return m_nNoOfContactWheels == 0;
}

// 0x6B67A0
void CBike::DebugCode() {
    // NOP
}

// 0x6B6D40
void CBike::DoSoftGroundResistance(uint32& arg0) {
    ((void(__thiscall*)(CBike*, uint32&))0x6B6D40)(this, arg0);
}

// 0x6B7130
void CBike::PlayHornIfNecessary() {
    if (m_autoPilot.carCtrlFlags.bHonkAtCar || m_autoPilot.carCtrlFlags.bHonkAtPed)
        PlayCarHorn();
}

// 0x6B7150
void CBike::CalculateLeanMatrix() {
    if (m_bLeanMatrixCalculated)
        return;

    CMatrix mat;
    mat.SetRotateX(fabs(m_RideAnimData.LeanAngle) * -0.05f);
    mat.RotateY(m_RideAnimData.LeanAngle);
    m_mLeanMatrix = GetMatrix();
    m_mLeanMatrix = m_mLeanMatrix * mat;
    // place wheel back on ground
    m_mLeanMatrix.GetPosition() += GetUp() * (1.0f - cos(m_RideAnimData.LeanAngle)) * GetColModel()->GetBoundingBox().m_vecMin.z;
    m_bLeanMatrixCalculated = true;
}

// 0x6B7F90
void CBike::FixHandsToBars(CPed* rider) {
    ((void(__thiscall*)(CBike*, CPed*))0x6B7F90)(this, rider);
}

// 0x6BEEB0
void CBike::PlaceOnRoadProperly() {
    ((void(__thiscall*)(CBike*))0x6BEEB0)(this);
}

// 0x6BF230
void CBike::GetCorrectedWorldDoorPosition(CVector& out, CVector arg1, CVector arg2) {
    ((void(__thiscall*)(CBike*, CVector&, CVector, CVector))0x6BF230)(this, out, arg1, arg2);
}

// 0x6BEA10
void CBike::BlowUpCar(CEntity* damager, bool bHideExplosion) {
    plugin::CallMethod<0x6BEA10, CBike*, CEntity*, uint8>(this, damager, bHideExplosion);
}

// 0x6B7050
void CBike::Fix() {
    vehicleFlags.bIsDamaged = false;
    bikeFlags.bEngineOnFire = false;
    m_nWheelStatus[0] = 0;
    m_nWheelStatus[1] = 0;
}

// 0x6BD090
void CBike::PreRender() {
    plugin::CallMethod<0x6BD090, CBike*>(this);
}

// 0x6BDE20
void CBike::Render() {
    auto savedRef = 0;
    RwRenderStateGet(rwRENDERSTATEALPHATESTFUNCTIONREF, &savedRef);
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, RWRSTATE(1));

    m_nTimeTillWeNeedThisCar = CTimer::GetTimeInMS() + 3000;
    CVehicle::Render();

    if (m_renderLights.m_bRightFront) {
        CalculateLeanMatrix();
        CVehicle::DoHeadLightBeam(eVehicleLightId::MAIN, m_mLeanMatrix, true);
    }

    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, RWRSTATE(savedRef));
}

// 0x6BCFC0
void CBike::Teleport(CVector destination, bool resetRotation) {
    CWorld::Remove(this);

    GetPosition() = destination;
    if (resetRotation)
        SetOrientation(0.0f, 0.0f, 0.0f);

    ResetMoveSpeed();
    ResetTurnSpeed();
    ResetSuspension();

    CWorld::Add(this);
}

// 0x6B8EC0
void CBike::VehicleDamage(float damageIntensity, eVehicleCollisionComponent component, CEntity* damager, CVector* vecCollisionCoors, CVector* vecCollisionDirection, eWeaponType weapon) {
    plugin::CallMethod<0x6B8EC0, CBike*, float, eVehicleCollisionComponent, CEntity*, CVector*, CVector*, eWeaponType>(this, damageIntensity, component, damager, vecCollisionCoors, vecCollisionDirection, weapon);
}

// 0x6B89B0
void CBike::SetupSuspensionLines() {
    plugin::CallMethod<0x6B89B0, CBike*>(this);
}

// 0x6B8970
void CBike::SetModelIndex(uint32 index) {
    CVehicle::SetModelIndex(index);
    SetupModelNodes();
}

// 0x6B5960
void CBike::SetupModelNodes() {
    std::ranges::fill(m_aBikeNodes, nullptr);
    CClumpModelInfo::FillFrameArray(GetRpClump(), m_aBikeNodes.data());
}

// 0x6B7080
void CBike::PlayCarHorn() {
    plugin::CallMethod<0x6B7080, CBike*>(this);
}

// 0x6B7070
void CBike::SetupDamageAfterLoad() {
    // NOP
}

// 0x6B6950
void CBike::DoBurstAndSoftGroundRatios() {
    plugin::CallMethod<0x6B6950, CBike*>(this);
}

// 0x6B67E0
bool CBike::SetUpWheelColModel(CColModel* wheelCol) {
    return plugin::CallMethodAndReturn<bool, 0x6B67E0, CBike*, CColModel*>(this, wheelCol);
}

// 0x6B67B0
void CBike::RemoveRefsToVehicle(CEntity* entityToRemove) {
    for (auto& entity: m_aGroundPhysicalPtrs) {
        if (entity == entityToRemove)
            entity = nullptr;
    }
}

// 0x6B6620
void CBike::ProcessControlCollisionCheck(bool applySpeed) {
    const CMatrix oldMat = GetMatrix();
    SetIsStuck(false);
    SkipPhysics();
    physicalFlags.bSkipLineCol     = false;
    physicalFlags.bProcessingShift = false;
    m_fMovingSpeed                 = 0.0f;
    rng::fill(m_aWheelRatios, 1.0f);

    if (applySpeed) {
        ApplyMoveSpeed();
        ApplyTurnSpeed();

        for (auto i = 0; CheckCollision() && i < 5; i++) {
            GetMatrix() = oldMat;
            ApplyMoveSpeed();
            ApplyTurnSpeed();
        }
    } else {
        const auto usesCollision = GetUsesCollision();
        SetUsesCollision(false);
        CheckCollision();
        SetUsesCollision(usesCollision);
    }

    SetIsStuck(false);
    SetIsInSafePosition(true);
}

// 0x6B5990
void CBike::GetComponentWorldPosition(int32 componentId, CVector& outPos) {
    if (IsComponentPresent(componentId))
        outPos = RwFrameGetLTM(m_aBikeNodes[componentId])->pos;
    else
        NOTSA_LOG_DEBUG("BikeNode missing: model={}, nodeIdx={}", m_nModelIndex, componentId);
}

// 0x6B58D0
void CBike::ProcessOpenDoor(CPed* ped, uint32 doorComponentId, uint32 animGroup, uint32 animId, float fTime) {
    // NOP
}

