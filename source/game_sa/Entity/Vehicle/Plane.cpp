#include "StdInc.h"

#include "Plane.h"
#include "CarCtrl.h"
#include "FireManager.h"

auto& HARRIER_NOZZLE_ROTATERATE = StaticRef<float>(0x8D33DC);       // 25.0f
auto& PLANE_DAMAGE_WAVE_COUNTER_VAR = StaticRef<float>(0x8D33E0);   // 0.75f
auto& PLANE_DAMAGE_THRESHHOLD = StaticRef<float>(0x8D33E4);         // 500.0f
auto& PLANE_DAMAGE_SCALE_MASS = StaticRef<float>(0x8D33E8);         // 10000.0f
auto& PLANE_DAMAGE_DESTROY_THRESHHOLD = StaticRef<float>(0x8D33EC); // 5000.0f
auto& vecRCBaronGunPos = StaticRef<CVector>(0x8D33F0);            // <0.0f, 0.45f, 0.0f>

void CPlane::InjectHooks() {
    RH_ScopedVirtualClass(CPlane, 0x871948, 71);
    RH_ScopedCategory("Vehicle");

    RH_ScopedInstall(Constructor, 0x6C8E20);
    RH_ScopedInstall(InitPlaneGenerationAndRemoval, 0x6CAD90);
    RH_ScopedVMTInstall(SetUpWheelColModel, 0x6C9140);
    RH_ScopedVMTInstall(BurstTyre, 0x6C9150);
    RH_ScopedVMTInstall(PreRender, 0x6C94A0, { .Reversed = false });
    RH_ScopedVMTInstall(Render, 0x6CAB70);
    RH_ScopedInstall(IsAlreadyFlying, 0x6CAB90);
    RH_ScopedVMTInstall(Fix, 0x6CABB0);
    RH_ScopedVMTInstall(SetupDamageAfterLoad, 0x6CAC10);
    RH_ScopedInstall(SetGearUp, 0x6CAC20);
    RH_ScopedInstall(SetGearDown, 0x6CAC70);
    RH_ScopedVMTInstall(OpenDoor, 0x6CACB0);
    RH_ScopedVMTInstall(ProcessControl, 0x6C9260);
    RH_ScopedVMTInstall(ProcessControlInputs, 0x6CADD0);
    RH_ScopedVMTInstall(ProcessFlyingCarStuff, 0x6CB7C0);
    RH_ScopedVMTInstall(VehicleDamage, 0x6CC4B0, { .Reversed = false });
    RH_ScopedInstall(CountPlanesAndHelis, 0x6CCA50);
    RH_ScopedInstall(AreWeInNoPlaneZone, 0x6CCAA0);
    RH_ScopedInstall(AreWeInNoBigPlaneZone, 0x6CCBB0);
    RH_ScopedInstall(SwitchAmbientPlanes, 0x6CCC50, { .Reversed = false });
    RH_ScopedVMTInstall(BlowUpCar, 0x6CCCF0, { .Reversed = false });
    RH_ScopedInstall(FindPlaneCreationCoors, 0x6CD090, { .Reversed = false });
    RH_ScopedInstall(DoPlaneGenerationAndRemoval, 0x6CD2F0, { .Reversed = false });
}

// 0x6C8E20
CPlane::CPlane(int32 modelIndex, eVehicleCreatedBy createdBy) : CAutomobile(modelIndex, createdBy, true) {
    m_nVehicleSubType = VEHICLE_TYPE_PLANE;

    m_fLeftRightSkid               = 0.0f;
    m_fSteeringUpDown              = 0.0f;
    m_fSteeringLeftRight           = 0.0f;
    m_fAccelerationBreakStatus     = 0.0f;
    m_fAccelerationBreakStatusPrev = 1.0f;
    m_fPropSpeed                   = 0.0f;
    field_9C8                      = 0.0f;
    m_LandingGearAngle             = 0.0f;
    m_StallCounter                 = 0;
    m_planeCreationHeading         = 0.0f;
    m_planeHeading                 = 0.0f;
    m_planeHeadingPrev             = 0.0f;
    m_maxAltitude                  = 15.0f;
    m_altitude                     = 25.0f;
    m_minAltitude                  = 20.0f;
    m_forwardZ                     = 0;
    m_nStartedFlyingTime           = 0;
    m_fSteeringFactor              = 0.0f;

    if (m_nModelIndex != MODEL_VORTEX)
        physicalFlags.bDontCollideWithFlyers = true;

    m_nExtendedRemovalRange = 255;
    vehicleFlags.bNeverUseSmallerRemovalRange = true;
    vehicleFlags.bIsBig = true;

    auto& leftDoor = m_doors[DOOR_LEFT_FRONT];
    switch (modelIndex) {
    case MODEL_HYDRA:
    case MODEL_RUSTLER:
    case MODEL_CROPDUST:
        m_damageManager.SetDoorStatus(DOOR_LEFT_FRONT, DAMSTATE_OK);
        leftDoor.Init((3.0f * PI) / 5.0f, 0.0f, DOOR_AXIS_NEG_X, DOOR_AXIS_Y, DOOR_EXTRA_BASED);
        break;
    case MODEL_SHAMAL:
        m_damageManager.SetDoorStatus(DOOR_LEFT_FRONT, DAMSTATE_OK);
        leftDoor.Init(-((3.0f * PI) / 4.0f), 0.0f, DOOR_AXIS_Z, DOOR_AXIS_Y, DOOR_EXTRA_BASED);
        rwObjectSetFlags(GetFirstObject(m_aCarNodes[PLANE_WHEEL_LF]), 0);
        break;
    case MODEL_NEVADA:
        m_damageManager.SetDoorStatus(DOOR_LEFT_FRONT, DAMSTATE_OK);
        leftDoor.Init(-TWO_PI / 5.0f, 0.0f, DOOR_AXIS_NEG_Y, DOOR_AXIS_Z, DOOR_EXTRA_BASED);
        break;
    case MODEL_VORTEX:
        if (m_panels[FRONT_LEFT_PANEL].m_nFrameId == (uint16)-1)
            m_panels[FRONT_LEFT_PANEL].SetPanel(PLANE_GEAR_L, 1, -0.25f);
        break;
    case MODEL_STUNT:
        m_damageManager.SetDoorStatus(DOOR_LEFT_FRONT, DAMSTATE_OK);
        leftDoor.Init((3.0f * PI) / 5.0f, 0.0f, DOOR_AXIS_NEG_X, DOOR_AXIS_Y, DOOR_EXTRA_BASED);
        rwObjectSetFlags(GetFirstObject(m_aCarNodes[PLANE_WHEEL_LB]), 0);
        rwObjectSetFlags(GetFirstObject(m_aCarNodes[PLANE_WHEEL_RB]), 0);
        break;
    }

    CVector modelPos, localPos;
    for (auto wheelId = 0; wheelId < 4; wheelId++) {
        GetVehicleModelInfo()->GetWheelPosn(wheelId, modelPos, false);
        GetVehicleModelInfo()->GetWheelPosn(wheelId, localPos, true);
        m_wheelPosition[wheelId] = m_wheelPosition[wheelId] - modelPos.z + localPos.z;
    }

    m_planeDamageWave = 0;
    m_pGunParticles = nullptr;
    m_nFiringMultiplier = 16;
    m_FireMissilePressedTime = 0u;
    m_LastMissileTarget = nullptr;
    m_LastHSMissileStruct = 0u; // originally not initialized
    m_apJettrusParticles.fill(nullptr);

    m_pSmokeParticle = nullptr;

    if (m_nModelIndex == MODEL_HYDRA)
        m_wMiscComponentAngle = HARRIER_NOZZLE_ROTATE_LIMIT;

    m_bSmokeEjectorEnabled = false;
}

// 0x6C9160
CPlane::~CPlane() {
    if (m_pGunParticles) {
        for (auto i = 0; i < CVehicle::GetPlaneNumGuns(); i++) {
            if (auto& particle = m_pGunParticles[i]) {
                particle->Kill();
                g_fxMan.DestroyFxSystem(particle);
            }
        }
        delete[] m_pGunParticles;
        m_pGunParticles = nullptr;
    }

    for (auto particle : m_apJettrusParticles) {
        if (particle) {
            FxSystem_c::KillAndClear(particle);
        }
    }

    FxSystem_c::SafeKillAndClear(m_pSmokeParticle);

    m_vehicleAudio.Terminate();
}

// 0x6CAD90
void CPlane::InitPlaneGenerationAndRemoval() {
    GenPlane_Status = 0;
    GenPlane_LastTimeGenerated = 0;
    GenPlane_Active = true;
}

// 0x6CCCF0
void CPlane::BlowUpCar(CEntity* damager, bool bHideExplosion) {
    return plugin::CallMethod<0x6CCCF0, CPlane*, CEntity*, uint8>(this, damager, bHideExplosion);

    // untested \ wip
    if (!vehicleFlags.bCanBeDamaged)
        return;

    if (GetStatus() == STATUS_PLAYER || m_autoPilot.m_nCarMission == MISSION_PLANE_CRASH_AND_BURN || m_nModelIndex == MODEL_RCBARON) {
        if (damager == FindPlayerPed() || damager == FindPlayerVehicle()) {
            FindPlayerInfo().m_nHavocCaused += 20;
            FindPlayerInfo().m_fCurrentChaseValue += 10.0f;
            CStats::IncrementStat(STAT_COST_OF_PROPERTY_DAMAGED, (float)CGeneral::GetRandomNumberInRange(4000, 10'000));
        }

        if (GetStatus() == STATUS_PLAYER) { // strange
            if (m_pDriver) {
                m_pDriver->bDontRender = true;
            }
            for (auto& passenger : m_apPassengers) {
                if (passenger) {
                    passenger->bDontRender = true;
                }
            }
            m_nFlags &= 0xFFFFFF7E;
            ResetMoveSpeed();
            ResetTurnSpeed();
        }

        // m_nType = m_nType & 7 | STATUS_WRECKED;
        physicalFlags.bRenderScorched = true;
        m_nTimeWhenBlowedUp = CTimer::GetTimeInMS();
        CVisibilityPlugins::SetClumpForAllAtomicsFlag(GetRpClump(), eAtomicComponentFlag::ATOMIC_PIPE_NO_EXTRA_PASSES_LOD);
        m_damageManager.FuckCarCompletely(false);
        if (m_nModelIndex != MODEL_RCBARON) {
            CAutomobile::SetBumperDamage(FRONT_BUMPER, false);
            CAutomobile::SetBumperDamage(REAR_BUMPER, false);
            CAutomobile::SetDoorDamage(DOOR_BONNET, false);
            CAutomobile::SetDoorDamage(DOOR_BOOT, false);
            CAutomobile::SetDoorDamage(DOOR_LEFT_FRONT, false);
            CAutomobile::SetDoorDamage(DOOR_RIGHT_FRONT, false);
            CAutomobile::SetDoorDamage(DOOR_LEFT_REAR, false);
            CAutomobile::SetDoorDamage(DOOR_RIGHT_REAR, false);
            CAutomobile::SpawnFlyingComponent(static_cast<eCarNodes>(PLANE_WHEEL_LF), 1);

            // todo: shit
            if (auto node = m_aCarNodes[PLANE_WHEEL_LF]) {
                damager = 0;
                RwFrameForAllObjects(node, GetCurrentAtomicObjectCB, &damager);
                if (damager) {
                    rwObjectSetFlags(damager, 0); // RpAtomic* damager
                }
            }
        }
        // this->m_nBombLightsWinchFlags &= 0xF8u;
        m_fHealth = 0.0f;
        m_wBombTimer = 0;

        TheCamera.CamShake(0.4f, GetPosition());
        KillPedsInVehicle();
        // auto v23 = this->m_nFlags1 & 0xAF;
        // this->m_nBombLightsWinchFlags &= 0xE7u;
        // this->m_nFlags1 = v23;
        m_bSmokeEjectorEnabled = false;
        // this->m_nFlags6 = m_nFlags6 & 0x7F; // vehicleFlags.bSirenOrAlarm = false;
        // this->ucNPCVehicleFlags = this->ucNPCVehicleFlags & 0xFE;

        if (vehicleFlags.bIsAmbulanceOnDuty) {
            vehicleFlags.bIsAmbulanceOnDuty = false;
            --CCarCtrl::NumAmbulancesOnDuty;
        }

        if (vehicleFlags.bIsFireTruckOnDuty) {
            vehicleFlags.bIsFireTruckOnDuty = false;
            --CCarCtrl::NumFireTrucksOnDuty;
        }

        ChangeLawEnforcerState(0);
        gFireManager.StartFire(this, damager, 0.8f, 1, 7000, 0);
        CDarkel::RegisterCarBlownUpByPlayer(*this, 0);
        if (m_nModelIndex == MODEL_RCBARON) {
            CExplosion::AddExplosion(this, damager, EXPLOSION_RC_VEHICLE, GetPosition(), 0, 1, -1.0f, 0);
        } else {

            CExplosion::AddExplosion(this, damager, EXPLOSION_AIRCRAFT, GetPosition(), 0, 1, -1.0f, 0);
        }
    } else {
        m_autoPilot.SetCarMission(MISSION_PLANE_CRASH_AND_BURN);
        m_fHealth = 0.0f;
    }
}

// 0x6CABB0
void CPlane::Fix() {
    m_damageManager.ResetDamageStatus();
    if (m_pHandlingData->m_bNoDoors) {
        m_damageManager.SetDoorStatus(DOOR_LEFT_FRONT, DAMSTATE_NOTPRESENT);
        m_damageManager.SetDoorStatus(DOOR_RIGHT_FRONT, DAMSTATE_NOTPRESENT);
        m_damageManager.SetDoorStatus(DOOR_LEFT_REAR, DAMSTATE_NOTPRESENT);
        m_damageManager.SetDoorStatus(DOOR_RIGHT_REAR, DAMSTATE_NOTPRESENT);
    }
    SetupDamageAfterLoad();
}

// 0x6CACB0
void CPlane::OpenDoor(CPed* ped, int32 componentId, eDoors door, float doorOpenRatio, bool playSound) {
    CAutomobile::OpenDoor(ped, componentId, door, doorOpenRatio, playSound);

    if (m_nModelIndex != MODEL_STUNT)
        return;

    // Unfinished code R*, which removed in Android
    if (false) // byte_C1CAFC
    {
        CMatrix matrix(RwFrameGetMatrix(m_aCarNodes[componentId]), false);
        const auto y = m_doors[door].m_angle - m_doors[door].m_prevAngle + matrix.GetPosition().y;
        matrix.SetTranslate({matrix.GetPosition().x, y, matrix.GetPosition().z});
        matrix.UpdateRW();
    }
}

// 0x6CAC10
void CPlane::SetupDamageAfterLoad() {
    vehicleFlags.bIsDamaged = false;
}

// 0x6CC4B0
void CPlane::VehicleDamage(float damageIntensity, eVehicleCollisionComponent component, CEntity* damager, CVector* vecCollisionCoors, CVector* vecCollisionDirection, eWeaponType weapon) {
    plugin::CallMethod<0x6CC4B0, CPlane*, float, eVehicleCollisionComponent, CEntity*, CVector*, CVector*, eWeaponType>(this, damageIntensity, component, damager, vecCollisionCoors, vecCollisionDirection, weapon);
}

// 0x6CAB90
void CPlane::IsAlreadyFlying() {
    m_nStartedFlyingTime = CTimer::GetTimeInMS() - 20000;
}

// 0x6CAC20
void CPlane::SetGearUp() {
    m_LandingGearAngle = 1.0f;
    m_fAirResistance = m_pHandlingData->m_fDragMult / 1000.0f / 2.0f * m_pFlyingHandlingData->m_fGearUpR;
    m_damageManager.SetWheelStatus(CAR_WHEEL_FRONT_LEFT,  WHEEL_STATUS_MISSING);
    m_damageManager.SetWheelStatus(CAR_WHEEL_REAR_LEFT,   WHEEL_STATUS_MISSING);
    m_damageManager.SetWheelStatus(CAR_WHEEL_FRONT_RIGHT, WHEEL_STATUS_MISSING);
    m_damageManager.SetWheelStatus(CAR_WHEEL_REAR_RIGHT,  WHEEL_STATUS_MISSING);
}

// 0x6CAC70
void CPlane::SetGearDown() {
    m_LandingGearAngle = 0.0f;
    m_fAirResistance = m_pHandlingData->m_fDragMult / 1000.0f / 2.0f;
    m_damageManager.SetWheelStatus(CAR_WHEEL_FRONT_LEFT,  WHEEL_STATUS_OK);
    m_damageManager.SetWheelStatus(CAR_WHEEL_REAR_LEFT,   WHEEL_STATUS_OK);
    m_damageManager.SetWheelStatus(CAR_WHEEL_FRONT_RIGHT, WHEEL_STATUS_OK);
    m_damageManager.SetWheelStatus(CAR_WHEEL_REAR_RIGHT,  WHEEL_STATUS_OK);
}

// 0x6CCA50
uint32 CPlane::CountPlanesAndHelis() {
    uint32 counter = 0;
    for (auto& vehicle : GetVehiclePool()->GetAllValid()) {
        if (vehicle.IsSubHeli() || vehicle.IsSubPlane()) {
            counter++;
        }
    }
    return counter;
}

// 0x6CCAA0
bool CPlane::AreWeInNoPlaneZone() {
    const auto& camPos = TheCamera.GetPosition();
    constexpr CVector vec1 = { -1073.0f, -675.0f, 50.0f };

    return DistanceBetweenPoints(vec1, camPos) < 200.0f ||
           camPos.x > -2743.0f && camPos.x < -2626.0f && camPos.y > 1300.0f && camPos.y < 2200.0f || // todo: Is point inside
           camPos.x > -1668.0f && camPos.x < -1122.0f && camPos.y > 541.0f && camPos.y < 1118.0f;
}

// 0x6CCBB0
bool CPlane::AreWeInNoBigPlaneZone() {
    // untested
    const auto& camPos = TheCamera.GetPosition();
    return DistanceBetweenPoints2D({ +1522.0f, -1237.0f }, camPos) < 800.0f ||
           DistanceBetweenPoints2D({ -1836.0f, +659.0f }, camPos) < 800.0f;
}

// 0x6CCC50
void CPlane::SwitchAmbientPlanes(bool enable) {
    plugin::Call<0x6CCC50, bool>(enable);
}

// 0x6CD090
void CPlane::FindPlaneCreationCoors(CVector* outCoors, CVector* outTargetCoors, float* outPlaneOrientation, float* outFlightHeight, bool isBigPlane) {
    plugin::Call<0x6CD090, CVector*, CVector*, float*, float*, bool>(outCoors, outTargetCoors, outPlaneOrientation, outFlightHeight, isBigPlane);
}

// 0x6CD2F0
void CPlane::DoPlaneGenerationAndRemoval() {
    plugin::Call<0x6CD2F0>();
}

// 0x6C9140
bool CPlane::SetUpWheelColModel(CColModel* wheelCol) {
    return false;
}

// 0x6C9150
bool CPlane::BurstTyre(uint8 tyreComponentId, bool bPhysicalEffect) {
    return false;
}

// 0x6C94A0
void CPlane::PreRender() {
    plugin::CallMethod<0x6C94A0, CPlane*>(this);
}

// 0x6CAB70
void CPlane::Render() {
    m_nTimeTillWeNeedThisCar = CTimer::GetTimeInMS() + 3000;
    CVehicle::Render();
}

// 0x6C9260
void CPlane::ProcessControl() {
    if (GetStatus() == STATUS_PLAYER && (m_nModelIndex == MODEL_CROPDUST || m_nModelIndex == MODEL_STUNT)) {
        const auto pad = CPad::GetPad(m_pDriver && m_pDriver->m_nPedType == PED_TYPE_PLAYER2 ? 1 : 0);
        if (pad->NewState.ShockButtonR && !pad->OldState.ShockButtonR) {
            m_bSmokeEjectorEnabled = !m_bSmokeEjectorEnabled;
        }
    }

    if (m_bSmokeEjectorEnabled) {
        if (!vehicleFlags.bEngineOn || vehicleFlags.bIsDrowning || !m_pDriver) {
            m_bSmokeEjectorEnabled = false;
        }
    }

    if (m_nModelIndex == MODEL_SKIMMER) {
        for (auto wheel = 0; wheel < 4; wheel++) {
            m_damageManager.SetWheelStatus((eCarWheel)wheel, WHEEL_STATUS_MISSING);
        }
    }

    CAutomobile::ProcessControl();

    m_vehicleAudio.m_DoCountStalls = (int16)m_StallCounter;
    if (m_StallCounter > 0) {
        m_StallCounter = 0;
    }

    ProcessWeapons();

    if (m_nModelIndex == MODEL_VORTEX) {
        m_WheelStates[0] = WHEEL_STATE_NORMAL;
        m_WheelStates[1] = WHEEL_STATE_NORMAL;
        m_WheelStates[2] = WHEEL_STATE_NORMAL;
        m_WheelStates[3] = WHEEL_STATE_NORMAL;
    }

    if (m_pSmokeParticle) {
        m_nSmokeTimer += (int32)(CTimer::GetTimeStep() * 0.02f * -1000.0f);

        RwMatrix mat;
        m_pSmokeParticle->GetCompositeMatrix(&mat);

        const auto  vel = -m_vecMoveSpeed * 5.0f;
        FxPrtMult_c prtMult{ 0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 1.0f, 0.1f };
        g_fx.m_SmokeHuge->AddParticle(mat.pos, vel, 0.00f, prtMult);
        g_fx.m_SmokeHuge->AddParticle(mat.pos, vel, 0.05f, prtMult);

        if ((int32)m_nSmokeTimer <= 0 || vehicleFlags.bIsDrowning) {
            m_pSmokeParticle->Kill();
            m_pSmokeParticle = nullptr;
        }
    }
}

// 0x6CADD0
void CPlane::ProcessControlInputs(uint8 playerNum) {
    const auto pad      = CPad::GetPad(playerNum);
    const auto fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
    const auto& mouse   = CPad::NewMouseControllerState.m_AmountMoved;

    const auto SteerTowards = [](float& value, float target, float timeStep) {
        value += (target - value) * timeStep * 0.2f;
    };
    const auto UseKeyboard = [&] {
        m_nLastControlInput = eControllerType::KEYBOARD;
        SteerTowards(m_fSteeringLeftRight, (float)pad->GetSteeringLeftRight() / 128.0f, CTimer::GetTimeStep());
        SteerTowards(m_fSteeringUpDown, (float)pad->GetSteeringUpDown() / 128.0f, CTimer::GetTimeStep());
    };
    const auto UseMouse = [&] {
        m_nLastControlInput = eControllerType::MOUSE;
        if (!pad->NewState.m_bVehicleMouseLook) {
            m_fSteeringLeftRight += mouse.x * 0.0015f;
            m_fSteeringUpDown    += mouse.y * 0.0015f;
        }
        // Slowly level out
        if (std::abs(m_fSteeringLeftRight) < 0.15f) {
            m_fSteeringLeftRight *= std::pow(0.99f, CTimer::GetTimeStep());
        }
        if (std::abs(m_fSteeringUpDown) < 0.15f) {
            m_fSteeringUpDown *= std::pow(0.99f, CTimer::GetTimeStep());
        }
    };

    if (CCamera::m_bUseMouse3rdPerson && m_bEnableMouseFlying) {
        const auto noPadSteering = [&] { return !pad->GetSteeringLeftRight() && !pad->GetSteeringUpDown(); };
        if (mouse.x != 0.0f || mouse.y != 0.0f) {
            UseMouse();
        } else if ((std::abs(m_fSteeringLeftRight) > 0.0f || std::abs(m_fSteeringUpDown) > 0.0f) && m_nLastControlInput == eControllerType::MOUSE && noPadSteering()) {
            UseMouse();
        } else if (!noPadSteering() || m_nLastControlInput != eControllerType::MOUSE) {
            UseKeyboard();
        }
    } else {
        UseKeyboard();
    }
    m_fSteeringLeftRight = std::clamp(m_fSteeringLeftRight, -1.0f, 1.0f);
    m_fSteeringUpDown    = std::clamp(m_fSteeringUpDown, -1.0f, 1.0f);

    // Rudder
    if (m_nModelIndex == MODEL_VORTEX) {
        SteerTowards(m_fLeftRightSkid, (float)pad->GetSteeringLeftRight() / 128.0f, CTimer::GetTimeStep());
    } else {
        const auto lookRight = (float)pad->GetLookRight();
        SteerTowards(m_fLeftRightSkid, pad->GetLookLeft() ? -1.0f : lookRight, CTimer::GetTimeStep());
    }
    m_fLeftRightSkid = std::clamp(m_fLeftRightSkid, -1.0f, 1.0f);

    m_fSteerAngle = -(DegreesToRadians(m_pHandlingData->m_fSteeringLock) * m_fLeftRightSkid * std::max(1.0f - fwdSpeed, 0.1f));
    if (m_nModelIndex == MODEL_VORTEX && pad->GetHandBrake()) {
        m_fSteerAngle    *= 1.5f;
        m_fLeftRightSkid *= 1.5f;
    }

    m_fAccelerationBreakStatus = (float)(pad->GetAccelerate() - pad->GetBrake()) * (1.0f / 255.0f);

    // Landing gear
    if (pad->NewState.ShockButtonR && !pad->OldState.ShockButtonR
        && std::ranges::all_of(m_fWheelsSuspensionCompression, [](float c) { return c == 1.0f; }) // In the air
        && m_pFlyingHandlingData->m_fGearUpR < 1.0f
        && m_nModelIndex != MODEL_RCBARON
    ) {
        if (m_LandingGearAngle == 0.0f) {
            m_LandingGearAngle += CTimer::GetTimeStep() * 0.02f;
            m_damageManager.SetAllWheelsState(WHEEL_STATUS_MISSING);
        } else if (m_LandingGearAngle == 1.0f) {
            m_LandingGearAngle = CTimer::GetTimeStep() * 0.02f - 1.0f;
        } else {
            m_LandingGearAngle *= -1.0f;
        }
    } else if (m_LandingGearAngle < 0.0f) {
        m_LandingGearAngle += CTimer::GetTimeStep() * 0.02f;
        if (m_LandingGearAngle >= 0.0f) {
            m_LandingGearAngle = 0.0f;
            m_fAirResistance   = m_pHandlingData->m_fDragMult / 1000.0f * 0.5f;
            m_damageManager.SetAllWheelsState(WHEEL_STATUS_OK);
        }
    } else if (m_LandingGearAngle > 0.0f && m_LandingGearAngle < 1.0f) {
        m_LandingGearAngle += CTimer::GetTimeStep() * 0.02f;
        if (m_LandingGearAngle >= 1.0f) {
            SetGearUp();
        }
    }

    // Hydra's thrust nozzles
    if (m_nModelIndex == MODEL_HYDRA && std::abs((float)pad->GetCarGunUpDown()) > 10.0f) {
        m_wMiscComponentAnglePrev = m_wMiscComponentAngle;
        const auto delta = (int16)((float)pad->GetCarGunUpDown() * CTimer::GetTimeStep() * HARRIER_NOZZLE_ROTATERATE / 128.0f);
        m_wMiscComponentAngle = (uint16)std::max((int32)m_wMiscComponentAngle + delta, 0);
        if (m_wMiscComponentAngle > HARRIER_NOZZLE_ROTATE_LIMIT) {
            m_wMiscComponentAngle = HARRIER_NOZZLE_ROTATE_LIMIT;
        }
    }

    vehicleFlags.bIsHandbrakeOn = false;
    m_GasPedal                  = 0.0f;
    if (fwdSpeed > 0.0f && pad->GetBrake()) {
        m_BrakePedal = (float)pad->GetBrake() * (fwdSpeed > 0.35f ? 1.0f / 510.0f : 1.0f / 255.0f);
    } else if (m_vecMoveSpeed.Magnitude() < 0.1f && pad->GetBrake() < 10 && pad->GetAccelerate() < 10) {
        m_BrakePedal = 0.5f;
    } else {
        m_BrakePedal = 0.0f;
    }

    if (pad->DisablePlayerControls) {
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

// 0x6CB7C0
void CPlane::ProcessFlyingCarStuff() {
    if (CTimer::GetTimeStep() <= 0.0f) {
        return;
    }

    {
        const auto mult = CGeneral::GetRandomNumberInRange(1.0f - PLANE_DAMAGE_WAVE_COUNTER_VAR, PLANE_DAMAGE_WAVE_COUNTER_VAR + 1.0f);
        m_planeDamageWave += (int32)(mult * (float)(uint32)(CTimer::GetTimeStep() * 0.02f * 1000.0f));
    }

    const auto speedFactor = std::min(m_vecMoveSpeed.Magnitude() * 3.0f, 1.0f);

    // The controls passed to the flight model, damage makes them wobble
    auto leftRightSkid     = m_fLeftRightSkid;
    auto steeringUpDown    = m_fSteeringUpDown;
    auto steeringLeftRight = m_fSteeringLeftRight;

    if (m_fHealth < 250.0f && GetStatus() == STATUS_PLAYER) {
        m_damageManager.SetAeroplaneCompStatus(12, DAMSTATE_DAMAGED);
        m_damageManager.SetAeroplaneCompStatus(13, DAMSTATE_DAMAGED);
        leftRightSkid += 0.5f;
        if (std::abs(GetRoll()) < 2.3561945f /* 3/4 PI */) {
            steeringLeftRight += 0.75f;
        }
        if (std::abs(GetRoll()) > HALF_PI) {
            steeringUpDown += 0.5f;
        }
    }

    if (m_nModelIndex != MODEL_RCBARON) {
        for (int32 comp = 12; comp < 25; comp++) {
            const auto status = (int32)m_damageManager.GetAeroplaneCompStatus((uint8)comp);
            if (!m_aCarNodes[comp] || status <= 0) {
                continue;
            }

            CBouncingPanel* panel = nullptr;
            for (auto& p : m_panels) { // NOTE: R* checks 4 panels here, but there are only 3
                if ((int16)p.m_nFrameId == comp) {
                    panel = &p;
                    break;
                }
            }

            const auto statusSq = (float)(status * status);
            // Wobbles a control surface, returns how much its panel moves the control
            const auto WobblePanel = [&](float range, float mult) {
                panel->m_vecPos.y += CGeneral::GetRandomNumberInRange(-range, range) * statusSq * CTimer::GetTimeStep() * speedFactor;
                return mult * panel->m_vecRotation.y;
            };

            float smokeSize;
            switch (comp) {
            case 12:
            case 13:
            case 14:
            case 15: { // Engine
                if (m_fAccelerationBreakStatus > 0.0f) {
                    const auto r    = CGeneral::GetRandomNumberInRange(1.0f - 0.8f, 0.8f + 1.0f);
                    const auto wave = std::sin((float)(uint32)m_planeDamageWave * TWO_PI / (float)2500u);
                    m_fAccelerationBreakStatus += (wave - 1.0f) * r * (float)status * (float)status * CTimer::GetTimeStep() * 0.2f;
                }
                smokeSize = (float)status * 0.5f;
                break;
            }
            case 16: { // Rudder
                const auto damage = (float)status * 0.2f;
                m_fLeftRightSkid *= 1.0f - damage;
                m_fLeftRightSkid += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f) * statusSq * CTimer::GetTimeStep() * speedFactor;
                leftRightSkid = m_fLeftRightSkid;
                if (panel) {
                    const auto v = WobblePanel(0.002f, 10.0f);
                    leftRightSkid = comp == 19 ? leftRightSkid + v : leftRightSkid - v;
                }
                smokeSize = damage;
                break;
            }
            case 17:
            case 18: { // Elevators
                const auto fStatus = (float)status;
                m_fSteeringUpDown *= 1.0f - fStatus * 0.2f;
                m_fSteeringUpDown += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f) * statusSq * CTimer::GetTimeStep() * speedFactor;
                steeringUpDown = m_fSteeringUpDown;
                if (panel) {
                    const auto v = WobblePanel(0.002f, 10.0f);
                    steeringUpDown = comp == 19 ? steeringUpDown + v : steeringUpDown - v;
                }
                smokeSize = fStatus * 0.15f;
                break;
            }
            case 19:
            case 20: { // Ailerons
                const auto fStatus = (float)status;
                m_fSteeringLeftRight *= 1.0f - fStatus * 0.2f;
                m_fSteeringLeftRight += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f) * statusSq * CTimer::GetTimeStep() * speedFactor;
                steeringLeftRight = m_fSteeringLeftRight;
                if (panel) {
                    const auto v = WobblePanel(0.002f, 10.0f);
                    steeringLeftRight = comp == 19 ? steeringLeftRight + v : steeringLeftRight - v;
                }
                smokeSize = fStatus * 0.25f;
                break;
            }
            default:
                continue;
            }

            // Smoke from the damaged part
            if (smokeSize <= 0.0f || vehicleFlags.bIsDrowning) {
                continue;
            }
            if (speedFactor <= 0.3f && (CGeneral::GetRandomNumber() & 7)) {
                continue;
            }
            if ((GetPosition() - TheCamera.GetPosition()).SquaredMagnitude() >= 6400.0f && GetStatus() != STATUS_PLAYER) {
                continue;
            }
            const auto node = m_aCarNodes[comp];
            if (!node) {
                continue;
            }

            auto pos = GetMatrix().TransformPoint(CVector{ RwFrameGetMatrix(node)->pos });
            FxPrtMult_c prtMult{ 0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 1.0f, smokeSize };

            auto vel = m_vecMoveSpeed * 0.25f * 50.0f;
            vel.x *= CGeneral::GetRandomNumberInRange(0.0f, 1.0f) * 0.2f + 0.9f;
            vel.y *= CGeneral::GetRandomNumberInRange(0.0f, 1.0f) * 0.2f + 0.9f;
            vel.z *= CGeneral::GetRandomNumberInRange(0.0f, 1.0f) * 0.2f + 0.9f;
            prtMult.m_fLife = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);

            pos.x += CGeneral::GetRandomNumberInRange(-smokeSize, smokeSize);
            pos.y += CGeneral::GetRandomNumberInRange(-smokeSize, smokeSize);
            pos.z += CGeneral::GetRandomNumberInRange(-smokeSize, smokeSize);
            g_fx.m_SmokeHuge->AddParticle(pos, vel, 0.0f, prtMult, -1.0f, 1.2f, 0.6f, false);
        }
    }

    // Propeller
    const auto status = GetStatus();
    if (status != STATUS_PLAYER && status != STATUS_REMOTE_CONTROLLED && status != STATUS_PHYSICS) {
        const auto minPropSpeed = CTimer::GetTimeStep() * 0.001f;
        if (m_fPropSpeed <= minPropSpeed) {
            m_fPropSpeed            = 0.0f;
            vehicleFlags.bEngineOn = false;
        } else {
            m_fPropSpeed  -= m_fPropSpeed > PLANE_STD_PROP_SPEED ? CTimer::GetTimeStep() * 0.003f : minPropSpeed;
            m_nFakePhysics = 0;
        }
        return;
    }

    auto targetPropSpeed = PLANE_STD_PROP_SPEED;
    if (m_fAccelerationBreakStatus > 0.0f) {
        targetPropSpeed = (PLANE_MAX_PROP_SPEED - PLANE_STD_PROP_SPEED) * m_fAccelerationBreakStatus + PLANE_STD_PROP_SPEED;
    } else if (m_fAccelerationBreakStatus < 0.0f) {
        targetPropSpeed = (PLANE_STD_PROP_SPEED - PLANE_MIN_PROP_SPEED) * m_fAccelerationBreakStatus + PLANE_STD_PROP_SPEED;
    }

    if (status == STATUS_PLAYER || status == STATUS_REMOTE_CONTROLLED) {
        // Don't fly above the ceiling
        const auto flightModel = m_nModelIndex != MODEL_RCBARON ? FLIGHTMODEL_PLANE : FLIGHTMODEL_RCPLANE;
        if (HeightAboveCeiling(GetPosition().z, flightModel) > 0.0f) {
            targetPropSpeed *= std::max(HeightAboveCeiling(GetPosition().z, flightModel) * 0.02f, 0.0f);
            m_fAccelerationBreakStatus = std::max(m_fAccelerationBreakStatus - HeightAboveCeiling(GetPosition().z, flightModel) * 0.04f, -1.0f);
        }
    }

    m_fPropSpeed += (targetPropSpeed - m_fPropSpeed) * CTimer::GetTimeStep() * PLANE_ROC_PROP_SPEED;

    if (vehicleFlags.bIsDrowning) {
        m_fPropSpeed               = 0.0f;
        m_fAccelerationBreakStatus = 0.0f;
        vehicleFlags.bEngineOn     = false;
    }

    if (m_nModelIndex == MODEL_RCBARON) {
        if (!vehicleFlags.bIsDrowning && vehicleFlags.bEngineOn) {
            FlyingControl(FLIGHTMODEL_RCPLANE, leftRightSkid, steeringUpDown, steeringLeftRight, m_fAccelerationBreakStatus);
        }
        return;
    }

    if (!vehicleFlags.bEngineOn) {
        return;
    }
    if (m_fPropSpeed <= PLANE_MIN_PROP_SPEED && m_vecMoveSpeed.SquaredMagnitude() <= 0.05f) {
        return;
    }

    if (m_nModelIndex == MODEL_HYDRA && GetStatus() == STATUS_PLAYER && m_wMiscComponentAngle >= HARRIER_NOZZLE_SWITCH_LIMIT) {
        // Hovering, fly like a heli using the Hunter's handling
        const auto origFlyingHandling = m_pFlyingHandlingData;
        m_pFlyingHandlingData = gHandlingDataMgr.GetFlyingPointer((uint8)CModelInfo::GetVehicleModelInfo(MODEL_HUNTER)->m_nHandlingId);
        if (m_fAccelerationBreakStatus > 0.0f || m_nNumContactWheels < 4 && !physicalFlags.bTouchingWater) {
            FlyingControl(FLIGHTMODEL_HELI, leftRightSkid, steeringUpDown, -steeringLeftRight, m_fAccelerationBreakStatus * 0.25f);
        }
        m_pFlyingHandlingData = origFlyingHandling;
        return;
    }

    FlyingControl(FLIGHTMODEL_PLANE, leftRightSkid, steeringUpDown, steeringLeftRight, m_fAccelerationBreakStatus);
}
