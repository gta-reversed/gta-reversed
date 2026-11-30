#include "StdInc.h"

#include "TaskSimpleCarSetPedInAsDriver.h"
#include "TaskUtilityLineUpPedWithCar.h"
#include "TaskSimpleCarSetPedOut.h"
#include "TaskSimpleCarDrive.h"
#include "TaskComplexLeaveCar.h"
#include "TaskComplexLeaveCarAndDie.h"
#include "TaskComplexCarSlowBeDraggedOutAndStandUp.h"
#include "TaskSimpleBikeJacked.h"

#include <Events/EventLeaderEnteredCarAsDriver.h>
#include <Events/EventCopCarBeingStolen.h>


// 0x6470E0
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle* targetVehicle, CTaskUtilityLineUpPedWithCar* lineUpUtility) :
    m_TargetVehicle{ targetVehicle },
    m_LineUpUtility{ lineUpUtility } {
}

// 0x649E00
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(const CTaskSimpleCarSetPedInAsDriver& o) :
    CTaskSimpleCarSetPedInAsDriver{ o.m_TargetVehicle, o.m_LineUpUtility } {
    m_IsWarpingInToCar    = o.m_IsWarpingInToCar;
    m_DoorFlagsToClear    = o.m_DoorFlagsToClear;
    m_NumGettingInToClear = o.m_NumGettingInToClear;
}

// notsa
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle* targetVehicle, bool warpingInToCar, CTaskUtilityLineUpPedWithCar* utility) : // NOTSA
    CTaskSimpleCarSetPedInAsDriver{ targetVehicle, utility } {
    m_IsWarpingInToCar = warpingInToCar;
}

// 0x64B950
bool CTaskSimpleCarSetPedInAsDriver::ProcessPed(CPed* ped) {
    if (notsa::bugfixes::GenericCrashing) {
        if (!m_TargetVehicle) {
            return true;
        }
    }

    // 0x64b984
    ped->SetVehicle(m_TargetVehicle);

    // 0x64b9b6
    if (auto* const drvr = m_TargetVehicle->GetDriver()) {
        if (!ped->m_pVehicle->IsDriver(ped)) {
            if (!drvr->GetTaskManager().HasAnyOf<CTaskComplexLeaveCar, CTaskComplexCarSlowBeDraggedOutAndStandUp, CTaskComplexLeaveCarAndDie, CTaskSimpleBikeJacked>()) {
                CTaskSimpleCarSetPedOut{
                    m_TargetVehicle,
                    (eTargetDoor)CCarEnterExit::ComputeTargetDoorToExit(m_TargetVehicle, drvr),
                    true,
                    true
                }.ProcessPed(drvr);
            }
        }
    }

    // 0x64ba7b
    ped->m_fAimingRotation = ped->m_fCurrentRotation;

    // 0x64ba87
    if (m_IsWarpingInToCar) {
        ped->SetPosn(m_TargetVehicle->GetPosition());
    }

    // 0x64bae1
    if (auto* const grp = ped->GetGroup()) {
        if (grp->GetMembership().IsLeader(ped)) {
            if (!grp->GetIntelligence().GetCurrentEvent()) {
                grp->GetIntelligence().AddEvent(
                    CEventGroupEvent{
                        ped,
                        new CEventLeaderEnteredCarAsDriver{ m_TargetVehicle }
                    }
                );
            }
        }
    }
    m_TargetVehicle->SetDriver(ped);
    ped->bInVehicle = true;

    // 0x64bb70
    if (ped->IsPlayer()) {
        ped->GetPlayerData()->m_bPlayersGangActive = true;
        ped->AsPlayer()->ClearAdrenaline();
        if (!m_TargetVehicle->vehicleFlags.bHasBeenOwnedByPlayer) {
            m_TargetVehicle->vehicleFlags.bHasBeenOwnedByPlayer = true;
            CCrime::ReportCrime(
                CRIME_CAR_STEAL,
                m_TargetVehicle,
                FindPlayerPed()
            );
        }
    }

    // 0x64bbc4
    ped->UpdateStatEnteringVehicle();
    ped->SetMoveState(PEDMOVE_NONE);
    ped->SetMoveAnim();
    ped->SetUsesCollision(false);

    // 0x64bbe0
    if (m_TargetVehicle->m_nAlarmState == (uint16)-1) {
        m_TargetVehicle->m_nAlarmState = 15'000;
    }

    // 0x64bbf7
    m_TargetVehicle->vehicleFlags.bEngineOn = m_TargetVehicle->vehicleFlags.bEngineBroken != false;

    // 0x64bc17
    ped->SetPedState(PEDSTATE_DRIVING);

    // 0x64bc28
    if (ped->IsPlayer()) {
        m_TargetVehicle->SetStatus(STATUS_PLAYER);
    } else if (m_TargetVehicle->GetStatus() != STATUS_SIMPLE || ped->IsCreatedByMission()) {
        m_TargetVehicle->SetStatus(m_TargetVehicle->IsTrain() ? STATUS_TRAIN_NOT_MOVING : STATUS_PHYSICS);
    }

    // 0x64bc6a
    if (m_DoorFlagsToClear) {
        m_TargetVehicle->ClearGettingInFlags(m_DoorFlagsToClear);
    }

    // 0x64bc7f
    if (m_NumGettingInToClear) {
        m_TargetVehicle->m_nNumGettingIn -= m_NumGettingInToClear;
    }

    // 0x64bc8b
    CCarEnterExit::RemoveGetInAnims(ped);
    CCarEnterExit::AddInCarAnim(m_TargetVehicle, ped, false);

    // 0x64bad6
    ped->RemoveWeaponWhenEnteringVehicle(0);
    ped->bRenderPedInCar = !ped->IsCreatedByMission() || m_TargetVehicle->GetModelId() == MODEL_BUS;

    // 0x64bcd9
    ped->GetTaskManager().SetTask(
        new CTaskSimpleCarDrive{ m_TargetVehicle, m_IsWarpingInToCar ? nullptr : m_LineUpUtility, false },
        TASK_PRIMARY_DEFAULT
    );


    // 0x64bd51
    if (ped->IsPlayer()) {
        if (m_TargetVehicle->IsLawEnforcementVehicle()) {
            GetEventGlobalGroup()->Add(
                CEventCopCarBeingStolen{ ped, m_TargetVehicle}
            );
        }
    }

    return true;
}

void CTaskSimpleCarSetPedInAsDriver::InjectHooks() {
    RH_ScopedVirtualClass(CTaskSimpleCarSetPedInAsDriver, 0x86ee28, 9);
    RH_ScopedCategory("Tasks/TaskTypes");

    RH_ScopedConstructorInstall(0x6470E0, "1", {}, CVehicle*, CTaskUtilityLineUpPedWithCar*);
    RH_ScopedDestructorInstall(0x647170);

    RH_ScopedVMTInstall(Clone, 0x649E00);
    RH_ScopedVMTInstall(GetTaskType, 0x647150);
    RH_ScopedVMTInstall(MakeAbortable, 0x647160);
    RH_ScopedVMTInstall(ProcessPed, 0x64B950);
}
