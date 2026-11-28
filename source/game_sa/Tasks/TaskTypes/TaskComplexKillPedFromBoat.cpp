#include "StdInc.h"
#include "TaskComplexKillPedFromBoat.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskSimpleStandStill.h"

// 0x6227C0
CTaskComplexKillPedFromBoat::CTaskComplexKillPedFromBoat(CPed* targetPed) :
    m_TargetPed{ targetPed } {
}

// 0x622830
CTaskComplexKillPedFromBoat::~CTaskComplexKillPedFromBoat() {
    CEntity::SafeCleanUpRef(m_Ped);
}

// NOTSA (For 0x6238A0)
CTaskComplexKillPedFromBoat::CTaskComplexKillPedFromBoat(const CTaskComplexKillPedFromBoat& o) :
    CTaskComplexKillPedFromBoat{ o.m_TargetPed } {
}

// 0x622890
CTask* CTaskComplexKillPedFromBoat::CreateNextSubTask(CPed* ped) {
    return CreateSubTask(TASK_SIMPLE_STAND_STILL, ped);
}

// 0x622900
CTask* CTaskComplexKillPedFromBoat::CreateFirstSubTask(CPed* ped) {
    ped->SetStayInSamePlace(true);
    return CreateSubTask(TASK_SIMPLE_STAND_STILL, ped);
}

// 0x622980
CTask* CTaskComplexKillPedFromBoat::ControlSubTask(CPed* ped) {
    // Only cops care about the player in their boat
    const auto IsCopTargetingPlayer = [&] {
        return ped->m_nPedType == PED_TYPE_COP && m_Ped && m_Ped->IsPlayer();
    };
    const auto IsPlayerWanted = [] {
        return FindPlayerWanted()->GetWantedLevel() != eWantedLevel::WANTED_CLEAN;
    };
    const auto Say = [ped](eGlobalSpeechContext ctx) {
        AudioEngine.SayPedless(AE_SPEECH_PED, ctx, ped, 0, 1.f, false, false, false);
    };

    switch (const auto subtt = m_pSubTask->GetTaskType()) {
    case TASK_SIMPLE_STAND_STILL: { // 0x622AB8 - Waiting in the boat, go after the player as soon as they become wanted
        if (!IsCopTargetingPlayer() || !IsPlayerWanted()) {
            break;
        }
        if (!m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, nullptr)) {
            break;
        }
        return CreateSubTask(TASK_COMPLEX_KILL_PED_ON_FOOT, ped);
    }
    case TASK_COMPLEX_KILL_PED_ON_FOOT: { // 0x6229BA
        if (IsCopTargetingPlayer()) {
            if (m_Ped->IsInVehicle()) {
                if (m_Ped->m_pVehicle->m_vehicleAudio.m_AuSettings.VehicleAudioType == AE_BOAT) {
                    Say(CTX_GLOBAL_POLICE_BOAT);
                }
            } else if (m_Ped->physicalFlags.bSubmergedInWater) {
                Say(CTX_GLOBAL_POLICE_OVERBOARD);
            }
        }

        // 0x622A37 - Player is no longer wanted, go back to waiting
        if (!IsCopTargetingPlayer() || IsPlayerWanted()) {
            break;
        }
        if (!m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, nullptr)) {
            break;
        }
        return CreateSubTask(TASK_SIMPLE_STAND_STILL, ped);
    }
    default:
        NOTSA_UNREACHABLE_CASE(subtt);
    }
    return m_pSubTask;
}

CTask* CTaskComplexKillPedFromBoat::CreateSubTask(eTaskType taskType, CPed* ped) {
    switch (taskType) {
    case TASK_SIMPLE_STAND_STILL:
        return new CTaskSimpleStandStill{ 0, true };
    case TASK_COMPLEX_KILL_PED_ON_FOOT:
        return new CTaskComplexKillPedOnFoot{ m_TargetPed };
    default:
        NOTSA_UNREACHABLE_CASE(taskType);
    }
}
