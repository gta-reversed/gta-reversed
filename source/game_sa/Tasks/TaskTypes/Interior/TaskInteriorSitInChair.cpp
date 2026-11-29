#include "StdInc.h"
#include "TaskInteriorSitInChair.h"
#include "CarEnterExit.h"
#include "Ragdoll/IKChainManager.h"
#include "Interior/InteriorManager_c.h"
#include "Interior/InteriorGroup_c.h"
#include "Interior/InteriorInfo_t.h"

// 0x675C30
CTaskInteriorSitInChair::CTaskInteriorSitInChair(int32 getOutOfChairInterval, InteriorInfo_t* interiorInfo, bool sitInChairInstantly) :
    m_GetOutOfChairInterval{ getOutOfChairInterval },
    m_InteriorInfo{ interiorInfo },
    m_SitInChairInstantly{ sitInChairInstantly } {
}

// 0x675CF0
CTaskInteriorSitInChair::CTaskInteriorSitInChair(const CTaskInteriorSitInChair& o) :
    CTaskInteriorSitInChair{
        o.m_GetOutOfChairInterval,
        o.m_InteriorInfo,
        o.m_SitInChairInstantly
    } {
}

// 0x675C90
CTaskInteriorSitInChair::~CTaskInteriorSitInChair() {
    if (auto* const anim = std::exchange(m_Anim, nullptr)) {
        anim->SetDefaultDeleteCallback();
    }
}

// 0x675DD0
void CTaskInteriorSitInChair::FinishAnimCB(CAnimBlendAssociation* anim, void* data) {
    auto* const self   = notsa::cast<CTaskInteriorSitInChair>(static_cast<CTask*>(data));

    self->m_PrevAnimId = anim->GetAnimId();
    if (self->m_PrevAnimId == ANIM_ID_LOU_OUT || self->m_TaskAborting && self->m_PrevAnimId == ANIM_ID_LOU_IN) {
        anim->SetBlendDelta(-1000.f);
        self->m_LastAnimHasFinished = true;
    }

    self->m_Anim = nullptr;
}

// 0x675D60
bool CTaskInteriorSitInChair::MakeAbortable(CPed* ped, eAbortPriority priority, const CEvent* event) {
    if (priority == ABORT_PRIORITY_IMMEDIATE) {
        g_ikChainMan.AbortLookAtIfLooking(ped);
        if (m_Anim) {
            m_Anim->SetBlendDelta(-1000.f);
            m_Anim->SetDefaultDeleteCallback();
            m_Anim = nullptr;
        }
        return true;
    }
    m_TaskAborting = true;
    return false;
}

// 0x676D30
bool CTaskInteriorSitInChair::ProcessPed(CPed* ped) {
    constexpr auto HOUSE_ANIMS = (int32)(eInteriorGroupType::HOUSE);

    const auto animId          = m_Anim
        ? m_Anim->GetAnimId()
        : ANIM_ID_UNDEFINED;

    ped->SetMoveState(PEDMOVE_STILL);

    if (m_LastAnimHasFinished && !RpAnimBlendClumpGetAssociation(ped->GetRpClump(), ANIM_ID_LOU_OUT)) { // 0x676D5F
        return true;
    }

    if (m_TaskAborting) { // 0x676D7F
        if (!InteriorManager_c::AreAnimsLoaded(HOUSE_ANIMS)) {
            return true;
        }
        switch (animId) {
        case ANIM_ID_LOU_IN: // 0x676DA3
            m_Anim->SetBlendDelta(-8.f);
            break;
        case ANIM_ID_LOU_LOOP: // 0x676DB7
            if (!m_UpdatePedPos) {
                StartAnim(ped, ANIM_ID_LOU_OUT, 1000.f);
                m_UpdatePedPos = true;
                return false;
            }
            break;
        case ANIM_ID_LOU_OUT: // 0x676E0C
            m_Anim->SetSpeed(3.f);
            break;
        default:
            break;
        }
    }

    if (!m_Anim) { // 0x676E21
        if (InteriorManager_c::AreAnimsLoaded(HOUSE_ANIMS)) {
            switch (m_PrevAnimId) {
            case ANIM_ID_UNDEFINED: // 0x676E3D
                if (!m_SitInChairInstantly) {
                    StartAnim(ped, ANIM_ID_LOU_IN, 4.f);
                    break;
                }
                [[fallthrough]];
            case ANIM_ID_LOU_IN: // 0x676EC2
                m_GetOutOfChairTimer.Start(m_GetOutOfChairInterval);
                StartAnim(ped, ANIM_ID_LOU_LOOP, 1000.f);
                m_UpdatePedPos = true;
                break;
            default:
                break;
            }
        }
    } else {
        if (m_UpdatePedPos) { // 0x676F13
            const CVector pedPos = ped->GetPosition();
            const CVector newPos = animId == ANIM_ID_LOU_LOOP || animId == ANIM_ID_LOU_OUT
                ? ped->GetMatrix().TransformPoint(CCarEnterExit::ms_vecPedChairAnimOffset)
                : pedPos;
            if (animId == ANIM_ID_LOU_LOOP) { // 0x676F52
                ped->m_fAimingRotation = ped->m_fCurrentRotation = CGeneral::LimitRadianAngle(ped->m_fCurrentRotation + PI);
                ped->SetHeading(ped->m_fCurrentRotation);
            }
            ped->SetPosn({ newPos.x, newPos.y, pedPos.z });
            m_UpdatePedPos = false;
        }

        if (m_GetOutOfChairTimer.IsOutOfTime() && m_Anim->GetAnimId() != ANIM_ID_LOU_OUT) { // 0x676FF7
            StartAnim(ped, ANIM_ID_LOU_OUT, 1000.f);
            m_UpdatePedPos = true;
        }

        if (m_Anim->GetAnimId() == ANIM_ID_LOU_IN) { // 0x67704C
            const CVector pedToInfo = m_InteriorInfo->Pos - ped->GetPosition();
            const float   dist      = pedToInfo.Magnitude();
            // BUGFIX: The original divides by `dist` unchecked, NaN shift when the ped stands exactly on the seat (0x6770DA)
            const CVector shift            = notsa::bugfixes::GenericUB && dist == 0.f
                ? CVector{}
                : pedToInfo * (1.f / dist) * std::min(dist, 0.02f);
            ped->m_vecAnimMovingShiftLocal = {
                shift.Dot(ped->GetRight()),
                shift.Dot(ped->GetForward()),
            };
            // NOTE: The original uses `LimitRadianAngle(GetRadianAngleBetweenPoints())`, which gives -PI for a zero vector
            ped->m_fAimingRotation = m_InteriorInfo->Dir.Heading();
        }
    }

    if (m_Anim && m_Anim->GetAnimId() == ANIM_ID_LOU_LOOP) { // 0x6771A6
        if (!g_ikChainMan.IsLooking(ped) && CGeneral::GetRandomNumberInRange(0, 1'000) > 980) {
            if (auto* const grp = g_interiorMan.GetPedsInteriorGroup(ped)) {
                InteriorInfo_t* info{};
                Interior_c*     interior{};
                float           distSq{};
                grp->FindClosestInteriorInfo(0, ped->GetPosition(), 10.f, &info, &interior, &distSq);
                if (info) { // 0x67724C
                    g_ikChainMan.LookAt(
                        "TaskSitInChair",
                        ped,
                        nullptr,
                        CGeneral::GetRandomNumberInRange(10'000, 20'000),
                        BONE_UNKNOWN,
                        &info->Pos,
                        false,
                        0.25f,
                        500,
                        3,
                        false
                    );
                }
            }
        }
    } else { // 0x677294
        g_ikChainMan.AbortLookAtIfLooking(ped);
    }

    return false;
}

// NOTSA
void CTaskInteriorSitInChair::StartAnim(CPed* ped, AnimationId animId, float blendDelta) {
    if (m_Anim) {
        m_Anim->SetDefaultDeleteCallback();
    }
    m_Anim = CAnimManager::BlendAnimation(ped->GetRpClump(), ANIM_GROUP_INT_HOUSE, animId, blendDelta);
    m_Anim->SetFinishCallback(FinishAnimCB, this);
}

void CTaskInteriorSitInChair::InjectHooks() {
    RH_ScopedVirtualClass(CTaskInteriorSitInChair, 0x870314, 9);
    RH_ScopedCategory("Tasks/TaskTypes/Interior");

    RH_ScopedConstructorInstall(0x675C30, "1", {}, int32, InteriorInfo_t*, bool);
    RH_ScopedDestructorInstall(0x675C90);

    RH_ScopedGlobalInstall(FinishAnimCB, 0x675DD0);
    RH_ScopedVMTInstall(Clone, 0x675CF0);
    RH_ScopedVMTInstall(GetTaskType, 0x675C80);
    RH_ScopedVMTInstall(MakeAbortable, 0x675D60);
    RH_ScopedVMTInstall(ProcessPed, 0x676D30);
}
