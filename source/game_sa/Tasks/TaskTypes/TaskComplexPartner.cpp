#include "StdInc.h"

#include "TaskComplexPartner.h"
#include "TaskComplexPartnerChat.h"
#include "TaskSimpleStandStill.h"
#include "Ragdoll/IKChainManager.h"
#include "TaskComplexGoToPointAndStandStill.h"
#include "TaskComplexTurnToFaceEntityOrCoord.h"
#include "TaskComplexWanderStandard.h"

void CTaskComplexPartner::InjectHooks() {
    RH_ScopedVirtualClass(CTaskComplexPartner, 0x870664, 14);
    RH_ScopedCategory("Tasks/TaskTypes");
  
    RH_ScopedConstructorInstall(0x681E70, "1", {}, char *, CPed *, uint8, float, uint8, int32, CVector);
    RH_ScopedDestructorInstall(0x683A40);

    RH_ScopedInstall(CalcTargetPositions, 0x681FE0);
    RH_ScopedInstall(GetPartnerState, 0x6822B0);
    RH_ScopedVMTInstall(GetTaskType, 0x681F10);
    RH_ScopedVMTInstall(CreateNextSubTask, 0x683AD0);
    RH_ScopedVMTInstall(CreateFirstSubTask, 0x681F20);
    RH_ScopedVMTInstall(ControlSubTask, 0x6840D0);
    RH_ScopedVMTInstall(StreamRequiredAnims, 0x682310);
    RH_ScopedVMTInstall(RemoveStreamedAnims, 0x682370);
}

// 0x681E70
CTaskComplexPartner::CTaskComplexPartner(const char* commandName, CPed* partner, bool leadSpeaker, float distanceMultiplier, bool makePedAlwaysFacePartner, int8 updateDirectionCount, CVector point) :
    m_leadSpeaker{ leadSpeaker },
    m_makePedAlwaysFacePartner{ makePedAlwaysFacePartner },
    m_distanceMultiplier{ distanceMultiplier },
    m_updateDirectionCount{ updateDirectionCount },
    m_point{ point },
    m_partner{ partner } {
}

// 0x683A40
CTaskComplexPartner::~CTaskComplexPartner() {
    if (m_requiredAnimsStreamedIn) {
        if (strcmp(m_animBlockName, "") != 0) {
            CAnimManager::RemoveAnimBlockRef(CAnimManager::GetAnimationBlockIndex(m_animBlockName));
        }
        m_requiredAnimsStreamedIn = false;
    }
}


// 0x681FE0
void CTaskComplexPartner::CalcTargetPositions(CPed * ped, CVector * point, CVector * targetPoint) {
    const auto& pedPos      = ped->GetPosition();
    const auto& partnerPos  = m_partner->GetPosition();

    const CVector toPartner = partnerPos - pedPos;
    const CVector dir       = toPartner.Normalized();
    CVector       mid       = pedPos + toPartner * m_distanceMultiplier;

    if (!notsa::isa<CTaskComplexPartnerChat>(this)) {
        // Move the meeting point until it's far enough from both peds
        for (auto i = 0;; i++) {
            if (i > 10) {
                m_taskCompleted = true; // Couldn't find a good spot, `point` and `targetPoint` are left untouched
                return;
            }

            bool movedAwayFromPed = false;
            if (const auto d = CVector2D::Dist(mid, pedPos); d < 0.7f) {
                mid += dir * (0.75f - d);
                movedAwayFromPed = true;
            }
            if (const auto d = CVector2D::Dist(mid, partnerPos); d < 0.7f) {
                mid -= dir * (0.75f - d);
            } else if (!movedAwayFromPed) {
                break;
            }
        }
    }

    *point       = mid - dir * 0.5f;
    *targetPoint = mid + dir * 0.5f;
}

// 0x6822B0
int32 CTaskComplexPartner::GetPartnerState() {
    // NOTE: Looked up by `m_taskId` (the derived task's type, e.g. `TASK_COMPLEX_PARTNER_DEAL`), so `Find<CTaskComplexPartner>()` /
    //       `notsa::cast` can't be used: they check for `TASK_COMPLEX_PARTNER`, which the derived tasks never return from `GetTaskType()`
    if (const auto* const tPartnerOfPartner = static_cast<CTaskComplexPartner*>(m_partner->GetTaskManager().FindActiveTaskByType((eTaskType)m_taskId))) {
        return (int32)tPartnerOfPartner->m_partnerState;
    }
    return 0;
}

// 0x683AD0
CTask * CTaskComplexPartner::CreateNextSubTask(CPed * ped) {
    // NOTE: The partner's task is looked up by `m_taskId` here and below, see `GetPartnerState`
    const auto partnerTask = m_partner
        ? static_cast<CTaskComplexPartner*>(m_partner->GetTaskManager().FindActiveTaskByType((eTaskType)m_taskId))
        : nullptr;
    if (!partnerTask || partnerTask->m_partner != ped) {
        return nullptr;
    }

    const auto CreateStandStill = [] {
        return new CTaskSimpleStandStill{ 50, false, false, 8.f };
    };

    switch (m_partnerState) {
    case ePartnerState::WAITING_TO_SYNC: {
        if (!notsa::isa<CTaskSimpleStandStill>(m_pSubTask)) {
            return nullptr;
        }
        if (m_leadSpeaker) {
            CalcTargetPositions(ped, &m_point, &m_targetPoint);
            static_cast<CTaskComplexPartner*>(m_partner->GetTaskManager().FindActiveTaskByType((eTaskType)m_taskId))->m_point = m_targetPoint;
        }
        m_partnerState = ePartnerState::WAITING_FOR_TARGET_PT;
        return CreateStandStill();
    }
    case ePartnerState::WAITING_FOR_TARGET_PT: {
        if (!notsa::isa<CTaskSimpleStandStill>(m_pSubTask)) {
            return nullptr;
        }
        if (CVector2D{ m_point }.IsZero()) {
            return CreateStandStill();
        }
        m_partnerState          = ePartnerState::GOING_TO_TARGET;
        m_goToPointFrameCounter = 0;
        return new CTaskComplexGoToPointAndStandStill{ PEDMOVE_WALK, m_point, 0.1f, 0.f, false, true };
    }
    case ePartnerState::GOING_TO_TARGET: {
        switch (m_pSubTask->GetTaskType()) {
        case TASK_COMPLEX_GO_TO_POINT_AND_STAND_STILL:
            return new CTaskComplexTurnToFaceEntityOrCoord{ m_partner, 0.5f, 0.2f };
        case TASK_COMPLEX_TURN_TO_FACE_ENTITY:
            m_partnerState = ePartnerState::AT_TARGET;
            return CreateStandStill();
        default:
            return nullptr;
        }
    }
    case ePartnerState::AT_TARGET: { // The first one there gets `m_firstToTargetFlag = 0`
        const auto  partnerState = (ePartnerState)GetPartnerState();
        auto* const pt           = static_cast<CTaskComplexPartner*>(m_partner->GetTaskManager().FindActiveTaskByType((eTaskType)m_taskId));
        if (partnerState == ePartnerState::AT_TARGET || partnerState == ePartnerState::FINE_TUNING) {
            if (m_firstToTargetFlag == -1) {
                m_firstToTargetFlag = 0;
            }
            if (pt->m_firstToTargetFlag == -1) {
                pt->m_firstToTargetFlag = 1;
            }
            m_partnerState = ePartnerState::FINE_TUNING;
        } else {
            if (m_firstToTargetFlag == -1) {
                m_firstToTargetFlag = 1;
            }
            if (pt->m_firstToTargetFlag == -1) {
                pt->m_firstToTargetFlag = 0;
            }
            pt->m_point = m_targetPoint;
        }
        return CreateStandStill();
    }
    case ePartnerState::FINE_TUNING: {
        if (!m_makePedAlwaysFacePartner) {
            if ((ePartnerState)GetPartnerState() >= ePartnerState::FINE_TUNING) {
                // Make sure the ped wanders off the way it's facing after this
                auto* const tWander = notsa::dyn_cast_if_present<CTaskComplexWander>(ped->GetTaskManager().GetTaskPrimary(TASK_PRIMARY_DEFAULT));
                if (tWander && tWander->GetWanderType() == WANDER_TYPE_STANDARD) {
                    const auto& fwd    = ped->GetForward();
                    auto*       wander = new CTaskComplexWanderStandard{
                        PEDMOVE_WALK,
                        (uint8)CVector2D{ -fwd.x, -fwd.y }.NodeHeading(),
                        true
                    };
                    wander->SetMinNextScanTime(CTimer::GetTimeInMS() + 100'000);
                    ped->GetTaskManager().SetTask(wander, TASK_PRIMARY_DEFAULT);
                }
                m_partnerState = ePartnerState::DOING_PARTNER_SEQ;
            }
        } else if (m_firstToTargetFlag == 1) {
            if ((ePartnerState)GetPartnerState() == ePartnerState::DOING_PARTNER_SEQ) {
                m_partnerState = ePartnerState::DOING_PARTNER_SEQ;
            }
        } else {
            // Shuffle (max 0.02 per step) until we're 1m away from the partner
            const auto pedPos       = CVector2D{ ped->GetPosition() };
            const auto partnerPos   = CVector2D{ m_partner->GetPosition() };
            const auto partnerToPed = pedPos - partnerPos;
            if (const auto distSq = partnerToPed.SquaredMagnitude(); distSq > sq(0.99f) && distSq < sq(1.01f)) {
                m_partnerState = ePartnerState::DOING_PARTNER_SEQ;
            } else {
                const CVector2D toSpot         = partnerPos + partnerToPed.Normalized() - pedPos;
                const CVector2D shift          = toSpot.SquaredMagnitude() > sq(0.02f)
                    ? toSpot.Normalized() * 0.02f
                    : toSpot;
                const auto&     mat            = ped->GetMatrix();
                ped->m_vecAnimMovingShiftLocal = CVector2D{
                    mat.GetRight().x * shift.x + mat.GetRight().y * shift.y,
                    mat.GetForward().x * shift.x + mat.GetForward().y * shift.y,
                };
            }
        }
        return CreateStandStill();
    }
    case ePartnerState::DOING_PARTNER_SEQ: { // Both there, run the actual partner sequence (once per `m_updateDirectionCount`)
        if (m_requiredAnimsStreamedIn && m_updateDirectionCount) {
            m_updateDirectionCount--;
            return GetPartnerSequence();
        }
        return nullptr;
    }
    default:
        return nullptr;
    }
}

// 0x681F20
CTask * CTaskComplexPartner::CreateFirstSubTask(CPed * ped) {
    if (auto* const chat = notsa::dyn_cast<CTaskComplexPartnerChat>(this); chat && m_leadSpeaker) {
        if (chat->m_conversationEnabled) {
            if (CAEPedSpeechAudioEntity::RequestPedConversation(ped, m_partner)) {
                chat->m_pedConversationLoaded = true;
            } else if (chat->field_75) {
                chat->m_conversationEnabled = false;
            } else {
                return nullptr;
            }
        }
    }
    ped->StopPlayingHandSignal();
    return new CTaskSimpleStandStill{ 50, false, false, 8.f };
}

// 0x6840D0
CTask * CTaskComplexPartner::ControlSubTask(CPed * ped) {
    const auto IsPartnerStillWithUs = [&] {
        if (!m_partner) {
            return false;
        }
        // NOTE: Looked up by `m_taskId`, see `GetPartnerState`
        auto* const t = static_cast<CTaskComplexPartner*>(m_partner->GetTaskManager().FindActiveTaskByType((eTaskType)m_taskId));
        return t && t->m_partner == ped && !m_taskCompleted;
    };
    if ((m_partnerState > ePartnerState::WAITING_TO_SYNC || !m_partner || m_taskCompleted) && !IsPartnerStillWithUs()) {
        if (m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, nullptr)) {
            return nullptr;
        }
    }

    if (notsa::isa<CTaskComplexGoToPointAndStandStill>(m_pSubTask) && ++m_goToPointFrameCounter > 150) {
        if (m_pSubTask->MakeAbortable(ped, ABORT_PRIORITY_URGENT, nullptr)) {
            return nullptr;
        }
    }

    ped->DropEntityThatThisPedIsHolding(true);
    StreamRequiredAnims();
    if (g_ikChainMan.IsLooking(ped)) {
        g_ikChainMan.AbortLookAt(ped, 500);
    }
    return m_pSubTask;
}

// 0x682310
void CTaskComplexPartner::StreamRequiredAnims() {
    if (m_requiredAnimsStreamedIn) {
        return;
    }
    if (strcmp(m_animBlockName, "") != 0) {
        const auto idx = CAnimManager::GetAnimationBlockIndex(m_animBlockName);
        if (!CAnimManager::GetAnimBlocks()[idx].IsLoaded) {
            CStreaming::RequestModel(IFPToModelId(idx), STREAMING_KEEP_IN_MEMORY);
            return;
        }
        CAnimManager::AddAnimBlockRef(idx);
    }
    m_requiredAnimsStreamedIn = true;
}

// 0x682370
void CTaskComplexPartner::RemoveStreamedAnims() {
    if (!m_requiredAnimsStreamedIn) {
        return;
    }
    if (strcmp(m_animBlockName, "") != 0) {
        CAnimManager::RemoveAnimBlockRef(CAnimManager::GetAnimationBlockIndex(m_animBlockName));
    }
    m_requiredAnimsStreamedIn = false;
}
