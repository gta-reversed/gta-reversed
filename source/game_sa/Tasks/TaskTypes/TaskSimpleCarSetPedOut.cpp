#include "StdInc.h"

#include "TaskSimpleCarSetPedOut.h"
#include "TaskSimplePlayerOnFoot.h"
#include "TaskSimpleStandStill.h"
#include "TaskComplexWander.h"
#include "CarEnterExit.h"
#include "Garages.h"

// 0x6478B0
CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(CVehicle* targetVehicle, eTargetDoor nTargetDoor, bool bSwitchOffEngine, bool warpingOutOfCar) :
    m_nTargetDoor{ nTargetDoor },
    m_pTargetVehicle{ targetVehicle },
    m_bSwitchOffEngine{ bSwitchOffEngine },
    m_bWarpingOutOfCar{ warpingOutOfCar } {
}

CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(CVehicle* targetVehicle, eTargetDoor nTargetDoor, bool bSwitchOffEngine) :
    CTaskSimpleCarSetPedOut{ targetVehicle, nTargetDoor, bSwitchOffEngine, false } {
}

// 0x649F50
CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(const CTaskSimpleCarSetPedOut& o) :
    CTaskSimpleCarSetPedOut{ o.m_pTargetVehicle, o.m_nTargetDoor, o.m_bSwitchOffEngine, o.m_bWarpingOutOfCar } {
    m_bWarpingOutOfCar     = o.m_bWarpingOutOfCar;
    m_bFallingOutOfCar     = o.m_bFallingOutOfCar;
    m_bKnockedOffBike      = o.m_bKnockedOffBike;
    m_nDoorFlagsToClear    = o.m_nDoorFlagsToClear;
    m_nNumGettingInToClear = o.m_nNumGettingInToClear;
}

// 0x6479B0
void CTaskSimpleCarSetPedOut::PositionPedOutOfCollision(CPed* ped, CVehicle* veh, int32 door) {
    if (!veh) {
        veh = ped->m_pVehicle;
        if (!veh) {
            return;
        }
    }

    const auto heading = veh->GetHeading();
    ped->m_fCurrentRotation = ped->m_fAimingRotation = heading;
    ped->SetHeading(heading);

    if (veh->IsSubBoat()) {
        if (veh->m_pHandlingData->m_bSitInBoat) {
            ped->GetMatrix().GetPosition() += veh->GetUp() * 0.5f;
        }
        if (ped->TestCollision(false)) {
            auto& pos = ped->GetMatrix().GetPosition();
            if (veh->vehicleFlags.bIsDrowning) {
                pos.z -= 0.3f;
                if (!ped->TestCollision(false)) {
                    return;
                }
                pos.z += 0.3f;
            } else {
                pos -= ped->GetForward() * 0.3f;
                if (!ped->TestCollision(false)) {
                    // Standing on the boat
                    ped->m_vecMoveSpeed = veh->m_vecMoveSpeed * 0.9f;
                    ped->m_vecMoveSpeed.z -= 0.1f;
                    ped->bIsStanding = true;
                    if (!ped->m_standingOnEntity) {
                        ped->m_standingOnEntity = veh;
                        veh->RegisterReference(&ped->m_standingOnEntity);
                    }
                    return;
                }
                ped->GetMatrix().GetPosition() += ped->GetForward() * 0.3f;
            }
            ped->PositionPedOutOfCollision(door, veh, true);
            return;
        }

        // Standing on the boat
        ped->m_vecMoveSpeed = veh->m_vecMoveSpeed * 0.9f;
        ped->m_vecMoveSpeed.z -= 0.1f;
        ped->bIsStanding = true;
        if (!ped->m_standingOnEntity) {
            ped->m_standingOnEntity = veh;
            veh->RegisterReference(&ped->m_standingOnEntity);
        }
        return;
    }

    CWorld::pIgnoreEntity = veh;

    bool blocked = false;
    for (const auto zOffset : { -0.2f, +0.2f }) {
        const auto& pos = ped->GetPosition();
        const auto  hit = CWorld::TestSphereAgainstWorld(CVector{ pos.x, pos.y, pos.z + zOffset }, 0.4f, veh, true, true, false, false, false, false);
        if (hit && hit != veh->m_pAttachedTo) {
            blocked = true;
        }
    }
    if (!CWorld::GetIsLineOfSightClear(veh->GetPosition(), ped->GetPosition(), true, false, false, true, false, false, false) || blocked) {
        ped->PositionPedOutOfCollision(door, veh, true);
    }

    CWorld::pIgnoreEntity = nullptr;
}

// 0x647D10
bool CTaskSimpleCarSetPedOut::ProcessPed(CPed* ped) {
    ped->bInVehicle = false;
    ped->SetUsesCollision(true);
    ped->UpdateStatLeavingVehicle();
    if (!m_bKnockedOffBike) {
        PositionPedOutOfCollision(ped, nullptr, m_nTargetDoor);
    }
    CCarEnterExit::RemoveCarSitAnim(ped);
    ped->RestartNonPartialAnims();

    if (!m_bKnockedOffBike && !m_bFallingOutOfCar && !m_pTargetVehicle->IsBoat()) {
        ped->m_vecMoveSpeed = CVector{};
    }

    if (const auto veh = ped->m_pVehicle) {
        if (m_nDoorFlagsToClear) {
            m_pTargetVehicle->ClearGettingOutFlags(m_nDoorFlagsToClear);
        }
        if (m_nNumGettingInToClear) {
            m_pTargetVehicle->m_nNumGettingIn -= m_nNumGettingInToClear;
        }

        if (veh->m_pDriver == ped) {
            veh->RemoveDriver(!m_bSwitchOffEngine);
            ped->m_pVehicle->SetStatus(STATUS_ABANDONED);
            if (ped->m_pVehicle->m_nDoorLock == CARLOCK_COP_CAR) {
                ped->m_pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
            }
            if (ped->m_nPedType == PED_TYPE_COP && ped->m_pVehicle->IsLawEnforcementVehicle()) {
                ped->m_pVehicle->ChangeLawEnforcerState(false);
            }
        } else {
            veh->RemovePassenger(ped);
        }

        auto pos = ped->GetPosition();
        if (CGarages::IsPointWithinAnyGarage(pos)) {
            ped->m_pVehicle->m_nOverrideLights = NO_CAR_LIGHT_OVERRIDE;
            ped->m_pVehicle->vehicleFlags.bLightsOn = false;
        }
    }

    if (!m_bFallingOutOfCar && !m_bKnockedOffBike) {
        if (const auto veh = ped->m_pVehicle; veh && veh->IsSubBike()) {
            if (std::abs(veh->m_vecMoveSpeed.x) < 0.1f && std::abs(veh->m_vecMoveSpeed.y) < 0.1f) {
                veh->AsBike()->bikeFlags.bOnSideStand = true;
            }
        }
    }

    auto& tm = ped->GetTaskManager();
    if (ped->IsPlayer()) {
        tm.SetTask(new CTaskSimplePlayerOnFoot{}, TASK_PRIMARY_DEFAULT);
    } else if (ped->IsCreatedByMission()) {
        tm.SetTask(new CTaskSimpleStandStill{ 999'999, true, false, 8.0f }, TASK_PRIMARY_DEFAULT);
    } else {
        tm.SetTask(CTaskComplexWander::GetWanderTaskByPedType(ped), TASK_PRIMARY_DEFAULT);
    }

    ped->ReplaceWeaponWhenExitingVehicle();
    ped->bHasJustLeftCar = true;
    ped->m_nPedState     = PEDSTATE_IDLE;

    if (m_pTargetVehicle && m_pTargetVehicle->physicalFlags.bTouchingWater) {
        ped->physicalFlags.bTouchingWater = true;
    }
    return true;
}

void CTaskSimpleCarSetPedOut::InjectHooks() {
    RH_ScopedVirtualClass(CTaskSimpleCarSetPedOut, 0x86eeb8, 9);
    RH_ScopedCategory("Tasks/TaskTypes");

    RH_ScopedConstructorInstall(0x6478B0, "1", {}, CVehicle*, eTargetDoor, bool);
    RH_ScopedDestructorInstall(0x647950);

    RH_ScopedGlobalInstall(PositionPedOutOfCollision, 0x6479B0);

    RH_ScopedVMTInstall(Clone, 0x649F50);
    RH_ScopedVMTInstall(GetTaskType, 0x647930);
    RH_ScopedVMTInstall(MakeAbortable, 0x647940);
    RH_ScopedVMTInstall(ProcessPed, 0x647D10);
}
