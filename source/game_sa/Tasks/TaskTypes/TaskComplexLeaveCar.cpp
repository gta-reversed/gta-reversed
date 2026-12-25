#include "StdInc.h"

#include "TaskComplexLeaveCar.h"
#include "TaskSimpleCarWaitToSlowDown.h"
#include "TaskSimpleDie.h"
#include "TaskComplexGetUpAndStandStill.h"
#include "TaskSimplePause.h"
#include "TaskComplexLeaveBoat.h"
#include "TaskSimpleCarCloseDoorFromOutside.h"
#include "TaskSimpleCarDriveTimed.h"
#include "TaskSimpleCarWaitForDoorNotToBeInUse.h"
#include "TaskSimpleCarForcePedOut.h"
#include "TaskSimpleCarJumpOut.h"
#include "TaskSimpleCarGetOut.h"
#include "TaskSimpleCarSetPedOut.h"
#include "TaskComplexCarSlowBeDraggedOut.h"
#include "EventGroupEvent.h"
#include "EventLeaderExitedCarAsDriver.h"
#include "EventDamage.h"
#include "PedGroups.h"
#include "CarEnterExit.h"

void CTaskComplexLeaveCar::InjectHooks() {
    RH_ScopedVirtualClass(CTaskComplexLeaveCar, 0x86e828, 11);
    RH_ScopedCategory("Tasks/TaskTypes");

    RH_ScopedConstructorInstall(0x62F1A0, "1", {}, CVehicle*, int32, int32);
    RH_ScopedConstructorInstall(0x63B8C0, "2", {}, CVehicle*, int32, int32, bool, bool);
    RH_ScopedDestructorInstall(0x63B970);

    RH_ScopedInstall(ComputeTargetDoor, 0x63BAB0);
    RH_ScopedInstall(SetVehicleFlags, 0x63BA00);
    RH_ScopedInstall(CreateLineUpUtility, 0x63BAE0);
    RH_ScopedInstall(CreateSubTask, 0x641530);
    RH_ScopedVMTInstall(Clone, 0x63D9E0);
    RH_ScopedVMTInstall(GetTaskType, 0x63B960);
    RH_ScopedVMTInstall(MakeAbortable, 0x641100);
    RH_ScopedVMTInstall(CreateNextSubTask, 0x6419F0);
    RH_ScopedVMTInstall(CreateFirstSubTask, 0x641FC0);
    RH_ScopedVMTInstall(ControlSubTask, 0x6421B0);
}

// 0x62F1A0
CTaskComplexLeaveCar::CTaskComplexLeaveCar(CVehicle* targetVehicle, int32 nTargetDoor, int32 nDelayTime) :
    CTaskComplexLeaveCar(targetVehicle, nTargetDoor, nDelayTime, false, true) {
    m_bDie = true;
}

// 0x63B8C0
CTaskComplexLeaveCar::CTaskComplexLeaveCar(CVehicle* targetVehicle, int32 nTargetDoor, int32 nDelayTime, bool bSensibleLeaveCar, bool bForceGetOut) :
    m_nTargetDoor{ nTargetDoor },
    m_nDelayTime{ nDelayTime },
    m_bSensibleLeaveCar{ bSensibleLeaveCar },
    m_pTargetVehicle{ targetVehicle },
    m_bForceGetOut{ bForceGetOut } {
}

// 0x63D9E0
CTaskComplexLeaveCar::CTaskComplexLeaveCar(const CTaskComplexLeaveCar& o) :
    CTaskComplexLeaveCar{ o.m_pTargetVehicle, o.m_nTargetDoor, o.m_nDelayTime, o.m_bSensibleLeaveCar, o.m_bForceGetOut } {
}

// 0x63B970
CTaskComplexLeaveCar::~CTaskComplexLeaveCar() {
    if (m_pTargetVehicle) {
        m_pTargetVehicle->ClearGettingOutFlags(m_nDoorFlagsSet);
        m_pTargetVehicle->m_nNumGettingIn -= m_nNumGettingInSet;
    }
}

// 0x63BAB0
void CTaskComplexLeaveCar::ComputeTargetDoor(CPed* ped) {
    if (!m_nTargetDoor) {
        m_nTargetDoor = CCarEnterExit::ComputeTargetDoorToExit(m_pTargetVehicle, ped);
    }
}

namespace {
// NOTSA name, 0x646CF0 - Which of the door's getting in/out flags are set
void GetDoorInUseFlags(const CVehicle* vehicle, int32 door, bool& gettingIn, bool& gettingOut) {
    uint8 flag;
    switch (door) {
    case TARGET_DOOR_FRONT_RIGHT: flag = 4; break;
    case TARGET_DOOR_REAR_RIGHT:  flag = 8; break;
    case TARGET_DOOR_DRIVER:      flag = 1; break;
    case TARGET_DOOR_REAR_LEFT:   flag = 2; break;
    default:                      return;
    }
    if (vehicle->m_nGettingInFlags & flag) {
        gettingIn = true;
    }
    if (vehicle->m_nGettingOutFlags & flag) {
        gettingOut = true;
    }
}
}; // namespace

// 0x63BA00
void CTaskComplexLeaveCar::SetVehicleFlags(CPed* ped) {
    m_nDoorFlagsSet = (uint8)CCarEnterExit::ComputeDoorFlag(m_pTargetVehicle, m_nTargetDoor, true);
    m_pTargetVehicle->SetGettingOutFlags(m_nDoorFlagsSet);
    m_nNumGettingInSet = 1;
    m_pTargetVehicle->m_nNumGettingIn++;

    if (const auto driver = m_pTargetVehicle->m_pDriver) {
        if (!driver->IsPlayer() && ped == driver && m_bSensibleLeaveCar) {
            m_pTargetVehicle->m_autoPilot.m_nCruiseSpeed = 0;
            m_pTargetVehicle->m_autoPilot.m_nCarMission  = MISSION_NONE;
        }
    }

    if (ped->IsPlayer() && ped == m_pTargetVehicle->m_pDriver) {
        m_pTargetVehicle->SetStatus(STATUS_FORCED_STOP);
    }
}

// 0x63BAE0
void CTaskComplexLeaveCar::CreateLineUpUtility() {
    m_pTaskUtilityLineUpPedWithCar = std::make_unique<CTaskUtilityLineUpPedWithCar>(CVector{}, 0, 0, m_nTargetDoor);
}

// NOTSA - Inlined in many places
void CTaskComplexLeaveCar::ClearVehicleFlags() {
    m_pTargetVehicle->ClearGettingOutFlags(m_nDoorFlagsSet);
    m_nDoorFlagsSet = 0;
    m_pTargetVehicle->m_nNumGettingIn -= m_nNumGettingInSet;
    m_nNumGettingInSet = 0;
}

// 0x641100
bool CTaskComplexLeaveCar::MakeAbortable(CPed* ped, eAbortPriority priority, const CEvent* event) {
    if (!m_pTargetVehicle) {
        return true;
    }

    // Abort the subtask, and clear our flags if that worked
    const auto AbortSubTask = [&] {
        const auto aborted = m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, event);
        if (aborted) {
            ClearVehicleFlags();
        }
        return aborted;
    };
    const auto IsKillingDamageEvent = [&] {
        return event && event->GetEventType() == EVENT_DAMAGE && static_cast<const CEventDamage*>(event)->HasKilledPed();
    };

    switch (priority) {
    case ABORT_PRIORITY_IMMEDIATE: {
        m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_IMMEDIATE, event);
        if (ped->bInVehicle) {
            if (!m_nTargetDoor) {
                ComputeTargetDoor(ped);
            }
            CTaskSimpleCarCloseDoorFromOutside closeDoor{ m_pTargetVehicle, (uint32)m_nTargetDoor, nullptr };
            closeDoor.MakeAbortable(ped, ABORT_PRIORITY_IMMEDIATE, event);

            CTaskSimpleCarSetPedOut setPedOut{ m_pTargetVehicle, (eTargetDoor)m_nTargetDoor, m_bSensibleLeaveCar };
            setPedOut.ProcessPed(ped);
        }
        ClearVehicleFlags();
        return true;
    }
    case ABORT_PRIORITY_URGENT: {
        switch (m_pSubTask->GetTaskType()) {
        case TASK_SIMPLE_DIE:
            return AbortSubTask();
        case TASK_SIMPLE_CAR_WAIT_TO_SLOW_DOWN:
        case TASK_COMPLEX_GET_UP_AND_STAND_STILL:
            if (IsKillingDamageEvent()) {
                return AbortSubTask();
            }
            break;
        case TASK_SIMPLE_CAR_JUMP_OUT: {
            if (!event) {
                return false;
            }
            const auto eventType = event->GetEventType();
            if (eventType != EVENT_IN_AIR && eventType != EVENT_IN_WATER) {
                break;
            }
            if (eventType == EVENT_IN_AIR) {
                m_bIsInAir = true;
            }
            if (!m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, event)) {
                return false;
            }

            float blendDelta;
            if (ped->GetActiveWeapon().m_Type == WEAPON_PARACHUTE && eventType == EVENT_IN_AIR && !m_pTargetVehicle->GetNumContactWheels()) {
                if (!m_pTargetVehicle->IsPlane() || m_pTargetVehicle->m_vecMoveSpeed.Magnitude() <= 0.2f) {
                    if (!ped->IsPlayer()) {
                        return false;
                    }
                    CColPoint cp{};
                    CEntity*  hitEntity{};
                    if (CWorld::ProcessVerticalLine(ped->GetPosition(), -10.0f, cp, hitEntity, true, false, false, true, false, false, nullptr)) {
                        return false;
                    }
                }
                blendDelta = 8.0f;
            } else {
                if (eventType != EVENT_IN_WATER || ped->m_vecMoveSpeed.z >= -0.3f) {
                    return false;
                }
                blendDelta = 16.0f;
            }
            CAnimManager::BlendAnimation(ped->GetRpClump(), ANIM_GROUP_DEFAULT, ANIM_ID_FALL_FRONT, blendDelta);
            return false;
        }
        }

        if (event && m_pSubTask->GetTaskType() == TASK_SIMPLE_CAR_DRIVE_TIMED) {
            return m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, event);
        }
        return false;
    }
    }
    return false;
}

// 0x6419F0
CTask* CTaskComplexLeaveCar::CreateNextSubTask(CPed* ped) {
    switch (m_pSubTask->GetTaskType()) {
    case TASK_SIMPLE_DIE:
    case TASK_SIMPLE_PAUSE:
        return CreateSubTask(TASK_FINISHED, ped);
    case TASK_COMPLEX_GET_UP_AND_STAND_STILL:
        return CreateSubTask(ped->bInVehicle ? TASK_SIMPLE_CAR_SET_PED_OUT : TASK_FINISHED, ped);
    case TASK_COMPLEX_LEAVE_BOAT:
        return CreateSubTask(m_bDie ? TASK_SIMPLE_DIE : TASK_FINISHED, ped);
    case TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_OUTSIDE:
        m_nDieAnimID = ANIM_ID_KO_SHOT_FRONT_0;
        return CreateSubTask(TASK_SIMPLE_CAR_SET_PED_OUT, ped);
    case TASK_SIMPLE_CAR_DRIVE_TIMED: {
        if (!ped->bInVehicle) {
            return CreateSubTask(TASK_FINISHED, ped);
        }
        if (!ped->m_pVehicle->IsPassenger(ped) && !ped->m_pVehicle->IsDriver(ped)) {
            ped->bInVehicle = false;
            return CreateSubTask(TASK_FINISHED, ped);
        }
        ComputeTargetDoor(ped);

        bool gettingIn{}, gettingOut{};
        GetDoorInUseFlags(m_pTargetVehicle, m_nTargetDoor, gettingIn, gettingOut);
        if (!m_bForceGetOut) {
            if (gettingOut) {
                return CreateSubTask(TASK_SIMPLE_CAR_WAIT_FOR_DOOR_NOT_TO_BE_IN_USE, ped);
            }
            if (gettingIn) {
                return CreateSubTask(TASK_FINISHED, ped);
            }
        }
        return CreateSubTask(TASK_SIMPLE_CAR_WAIT_TO_SLOW_DOWN, ped);
    }
    case TASK_SIMPLE_CAR_WAIT_TO_SLOW_DOWN: {
        CVehicle* const veh = m_pTargetVehicle;
        if (!veh->CanPedStepOutCar(false)) {
            SetVehicleFlags(ped);
            ped->SetPedState(PEDSTATE_IDLE);
            return CreateSubTask(TASK_SIMPLE_CAR_JUMP_OUT, ped);
        }

        const auto ForcePedOut = [&] {
            SetVehicleFlags(ped);
            ped->SetPedState(PEDSTATE_IDLE);
            CreateLineUpUtility();
            return CreateSubTask(TASK_SIMPLE_CAR_FORCE_PED_OUT, ped);
        };

        if (!CCarEnterExit::IsRoomForPedToLeaveCar(veh, m_nTargetDoor)) {
            // Try the door on the other side
            const auto& hf = veh->m_pHandlingData;
            int32 otherDoor = 0;
            switch (m_nTargetDoor) {
            case TARGET_DOOR_FRONT_RIGHT:
                if (veh->m_pDriver || veh->m_nGettingInFlags & 1) {
                    return ForcePedOut();
                }
                otherDoor = TARGET_DOOR_DRIVER;
                break;
            case TARGET_DOOR_REAR_RIGHT:
                if (veh->m_apPassengers[1] || veh->m_nGettingInFlags & 2) {
                    return ForcePedOut();
                }
                otherDoor = TARGET_DOOR_REAR_LEFT;
                break;
            case TARGET_DOOR_DRIVER:
                if (!veh->IsSubBike() && !hf->m_bTandemSeats && (veh->m_apPassengers[0] || veh->m_nGettingInFlags & 4)) {
                    return ForcePedOut();
                }
                otherDoor = TARGET_DOOR_FRONT_RIGHT;
                break;
            case TARGET_DOOR_REAR_LEFT:
                otherDoor = TARGET_DOOR_REAR_RIGHT;
                if (!veh->IsSubBike() && !hf->m_bTandemSeats && (veh->m_apPassengers[2] || veh->m_nGettingInFlags & 8)) {
                    return ForcePedOut();
                }
                break;
            }
            if (!CCarEnterExit::IsRoomForPedToLeaveCar(veh, otherDoor)) {
                return ForcePedOut();
            }
            if (hf->m_bForceDoorCheck && veh->IsSubAutomobile() && !veh->AsAutomobile()->m_aCarNodes[otherDoor]) {
                return ForcePedOut();
            }
            m_nTargetDoor = otherDoor;
        }

        SetVehicleFlags(ped);
        ped->SetPedState(PEDSTATE_IDLE);
        if (m_bDie) {
            return CreateSubTask(TASK_COMPLEX_CAR_SLOW_BE_DRAGGED_OUT, ped);
        }
        CreateLineUpUtility();
        return CreateSubTask(TASK_SIMPLE_CAR_GET_OUT, ped);
    }
    case TASK_SIMPLE_CAR_WAIT_FOR_DOOR_NOT_TO_BE_IN_USE:
        return CreateSubTask(TASK_SIMPLE_CAR_WAIT_TO_SLOW_DOWN, ped);
    case TASK_SIMPLE_CAR_GET_OUT: {
        m_pTaskUtilityLineUpPedWithCar->SetDoorOpenPosType(CTaskUtilityLineUpPedWithCar::LINE_UP_FALLING);

        CVehicle* const veh = m_pTargetVehicle;
        if ((!m_bForceGetOut || veh->m_nDoorLock != CARLOCK_UNLOCKED) && CCarEnterExit::CarHasDoorToClose(veh, m_nTargetDoor)) {
            return CreateSubTask(TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_OUTSIDE, ped);
        }
        if (veh->IsSubAutomobile() && CCarEnterExit::CarHasDoorToClose(veh, m_nTargetDoor)) {
            // Leave the door open
            auto&      dm     = veh->AsAutomobile()->GetDamageManager();
            const auto door   = (tComponent)m_nTargetDoor;
            const auto status = dm.GetDoorStatus_Component(door);
            if (status == DAMSTATE_OK || status == DAMSTATE_DAMAGED) {
                dm.SetDoorStatus_Component(door, (eDoorStatus)((int32)status + 1));
            }
        }
        return CreateSubTask(TASK_SIMPLE_CAR_SET_PED_OUT, ped);
    }
    case TASK_SIMPLE_CAR_FORCE_PED_OUT:
        return CreateSubTask(TASK_SIMPLE_CAR_SET_PED_OUT, ped);
    case TASK_SIMPLE_CAR_JUMP_OUT: {
        if (m_bDie) {
            m_nDieAnimID         = ANIM_ID_KO_SHOT_FRONT_0;
            m_fDieAnimBlendDelta = 1000.0f;
            m_fDieAnimSpeed      = 0.5f;
            return CreateSubTask(TASK_SIMPLE_DIE, ped);
        }
        CVehicle* const veh = m_pTargetVehicle;
        if (!veh || veh->IsSubBike() || veh->m_nVehicleType == VEHICLE_TYPE_QUAD) {
            return CreateSubTask(TASK_FINISHED, ped);
        }
        if (m_bIsInAir || ped->bIsDrowning) {
            return CreateSubTask(TASK_SIMPLE_CAR_SET_PED_OUT, ped);
        }
        ClearVehicleFlags();
        return CreateSubTask(TASK_COMPLEX_GET_UP_AND_STAND_STILL, ped);
    }
    case TASK_SIMPLE_CAR_SET_PED_OUT:
        return CreateSubTask(m_bDie ? TASK_SIMPLE_DIE : TASK_FINISHED, ped);
    case TASK_COMPLEX_CAR_SLOW_BE_DRAGGED_OUT: {
        m_nDieAnimID         = ANIM_ID_FLOOR_HIT;
        m_fDieAnimBlendDelta = 1000.0f;
        m_fDieAnimSpeed      = 0.5f;
        if (CVehicle* const veh = m_pTargetVehicle; veh && veh->m_nDoorLock == CARLOCK_COP_CAR) {
            veh->m_nDoorLock = CARLOCK_UNLOCKED;
        }
        return CreateSubTask(TASK_SIMPLE_DIE, ped);
    }
    default:
        return nullptr;
    }
}

// 0x641FC0
CTask* CTaskComplexLeaveCar::CreateFirstSubTask(CPed* ped) {
    if ((ped->m_nPedState == PEDSTATE_ARRESTED || ped->bIsBeingArrested) && ped->IsPlayer()) {
        return new CTaskSimplePause{ -1 };
    }

    if (!ped->bInVehicle) {
        NOTSA_LOG_DEBUG("CTaskComplexLeaveCar - ped not in car");
        return new CTaskSimplePause{ -1 };
    }

    if (m_pTargetVehicle->m_pDriver == ped) {
        if (const auto group = CPedGroups::GetPedsGroup(ped); group && group->GetMembership().IsLeader(ped)) {
            group->GetIntelligence().AddEvent(CEventGroupEvent{ ped, new CEventLeaderExitedCarAsDriver{} });
        }
        if (!ped->IsPlayer()) {
            ped->SetRadioStation();
        } else if (const auto veh = ped->m_pVehicle) {
            veh->m_vehicleAudio.PlayerAboutToExitVehicleAsDriver();
        }
    }

    if (m_pTargetVehicle->IsSubBoat()) {
        return new CTaskComplexLeaveBoat{ m_pTargetVehicle, 0 };
    }
    return new CTaskSimpleCarDriveTimed{ m_pTargetVehicle, m_nDelayTime };
}

// 0x6421B0
CTask* CTaskComplexLeaveCar::ControlSubTask(CPed* ped) {
    if (!m_pTargetVehicle) {
        return nullptr;
    }

    if (!ped->bInVehicle) {
        switch (m_pSubTask->GetTaskType()) {
        case TASK_SIMPLE_CAR_SET_PED_OUT:
        case TASK_SIMPLE_CAR_JUMP_OUT:
        case TASK_COMPLEX_GET_UP_AND_STAND_STILL:
        case TASK_SIMPLE_DIE:
            break;
        default:
            return CreateSubTask(TASK_SIMPLE_CAR_SET_PED_OUT, ped);
        }
    }

    if (!m_bSensibleLeaveCar && m_pSubTask->GetTaskType() == TASK_SIMPLE_CAR_WAIT_TO_SLOW_DOWN) {
        m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_LEISURE, nullptr);
    }
    return m_pSubTask;
}

// 0x641530
CTask* CTaskComplexLeaveCar::CreateSubTask(eTaskType taskType, CPed* ped) {
    using SlowDownType = CTaskSimpleCarWaitToSlowDown::SlowDownType;

    const auto lineUp = m_pTaskUtilityLineUpPedWithCar.get();
    switch (taskType) {
    case TASK_SIMPLE_DIE:
        return new CTaskSimpleDie{ ANIM_GROUP_DEFAULT, (AnimationId)m_nDieAnimID, m_fDieAnimBlendDelta, m_fDieAnimSpeed };
    case TASK_COMPLEX_GET_UP_AND_STAND_STILL:
        return new CTaskComplexGetUpAndStandStill{};
    case TASK_SIMPLE_PAUSE:
        return new CTaskSimplePause{ -1 };
    case TASK_COMPLEX_LEAVE_BOAT:
        return new CTaskComplexLeaveBoat{ m_pTargetVehicle, 0 };
    case TASK_SIMPLE_CAR_WAIT_TO_SLOW_DOWN: {
        SlowDownType type;
        if (m_bDie || !m_bSensibleLeaveCar) {
            type = SlowDownType::DONT_WAIT;
        } else {
            type = ped->IsPlayer() ? SlowDownType::SLOW_ENOUGH_TO_STEP_OR_JUMP : SlowDownType::SLOW_ENOUGH_TO_STEP;
        }
        return new CTaskSimpleCarWaitToSlowDown{ m_pTargetVehicle, type };
    }
    case TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_OUTSIDE:
        return new CTaskSimpleCarCloseDoorFromOutside{ m_pTargetVehicle, (uint32)m_nTargetDoor, lineUp };
    case TASK_SIMPLE_CAR_DRIVE_TIMED:
        return new CTaskSimpleCarDriveTimed{ m_pTargetVehicle, m_nDelayTime };
    case TASK_SIMPLE_CAR_WAIT_FOR_DOOR_NOT_TO_BE_IN_USE:
        return new CTaskSimpleCarWaitForDoorNotToBeInUse{ m_pTargetVehicle, (uint32)m_nTargetDoor, 0 };
    case TASK_SIMPLE_CAR_FORCE_PED_OUT:
        return new CTaskSimpleCarForcePedOut{ m_pTargetVehicle, m_nTargetDoor };
    case TASK_SIMPLE_CAR_JUMP_OUT:
        return new CTaskSimpleCarJumpOut{ m_pTargetVehicle, (uint32)m_nTargetDoor, lineUp };
    case TASK_SIMPLE_CAR_GET_OUT:
        return new CTaskSimpleCarGetOut{ m_pTargetVehicle, (uint32)m_nTargetDoor, lineUp };
    case TASK_SIMPLE_CAR_SET_PED_OUT:
        return new CTaskSimpleCarSetPedOut{ m_pTargetVehicle, (eTargetDoor)m_nTargetDoor, m_bSensibleLeaveCar };
    case TASK_COMPLEX_CAR_SLOW_BE_DRAGGED_OUT:
        return new CTaskComplexCarSlowBeDraggedOut{ m_pTargetVehicle, (eTargetDoor)m_nTargetDoor, true };
    default:
        return nullptr;
    }
}
