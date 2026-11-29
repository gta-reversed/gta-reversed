#include "StdInc.h"
#include <reversiblebugfixes/Bugs.hpp>

#include "TaskInteriorUseInfo.h"
#include "Interior/Interior_c.h"
#include "Interior/InteriorGroup_c.h"
#include "Interior/InteriorInfo_t.h"
#include "Interior/InteriorManager_c.h"
#include "TaskInteriorGoToInfo.h"
#include "TaskInteriorLieInBed.h"
#include "TaskInteriorShopKeeper.h"
#include "TaskInteriorSitAtDesk.h"
#include "TaskInteriorSitInChair.h"
#include "TaskSimpleRunAnim.h"
#include "TaskSimpleRunTimedAnim.h"
#include "TaskSimpleStandStill.h"
#include "TaskComplexSequence.h"

// 0x675A50
CTaskInteriorUseInfo::CTaskInteriorUseInfo(InteriorInfo_t* interiorInfo, Interior_c* interior, int32 duration, bool doInstantly) :
    m_IntInfo{ interiorInfo },
    m_Int{ interior },
    m_Duration{ duration },
    m_DoInstantly{ doInstantly } {
}

// NOTSA (0x675AB0 is `Clone`)
CTaskInteriorUseInfo::CTaskInteriorUseInfo(const CTaskInteriorUseInfo& o) :
    CTaskInteriorUseInfo{ o.m_IntInfo, o.m_Int, o.m_Duration, o.m_DoInstantly } {
}

// 0x675A90
CTaskInteriorUseInfo::~CTaskInteriorUseInfo() {
    if (m_IntInfo) {
        m_IntInfo->IsInUse = false;
    }
}

// 0x675B30
bool CTaskInteriorUseInfo::MakeAbortable(CPed* ped, eAbortPriority priority, CEvent const* event) {
    if (m_IntInfo->EntityIgnoredCollision) {
        ped->m_pEntityIgnoredCollision = nullptr;
    }
    return CTaskComplex::MakeAbortable(ped, priority, event);
}

// 0x676880
CTask* CTaskInteriorUseInfo::CreateNextSubTask(CPed* ped) {
    if (!m_IntInfo) {
        return nullptr;
    }
    if (notsa::isa<CTaskInteriorGoToInfo>(m_pSubTask)) {
        switch (m_IntInfo->Type) {
        case eInteriorInfoType::UNK_1: // 0x676969
            return new CTaskInteriorSitInChair{ m_Duration, m_IntInfo, m_DoInstantly };
        case eInteriorInfoType::UNK_2: // 0x6769B3
            return new CTaskSimpleStandStill{ 9'999'999 };
        case eInteriorInfoType::UNK_3: // 0x6768D1
            return new CTaskInteriorLieInBed{ m_Duration, m_IntInfo, false, m_DoInstantly };
        case eInteriorInfoType::UNK_4: // 0x67691D
            return new CTaskInteriorLieInBed{ m_Duration, m_IntInfo, true, m_DoInstantly };
        case eInteriorInfoType::UNK_5: { // 0x6769FD
            if (!InteriorManager_c::AreAnimsLoaded((int32)(eInteriorGroupType::HOUSE))) {
                break;
            }
            return new CTaskSimpleRunTimedAnim{
                ANIM_GROUP_INT_HOUSE,
                ANIM_ID_WASH_UP,
                m_DoInstantly ? 1000.f : 4.f,
                4.f,
                (uint32)(m_Duration),
                false
            };
        }
        case eInteriorInfoType::UNK_6: // 0x676A7B
            return new CTaskInteriorSitAtDesk{ m_Duration, m_IntInfo, m_DoInstantly };
        case eInteriorInfoType::UNK_7: { // 0x676AC5
            if (!InteriorManager_c::AreAnimsLoaded((int32)(eInteriorGroupType::OFFICE))) {
                break;
            }
            return new CTaskSimpleStandStill{ 5'000 };
        }
        case eInteriorInfoType::UNK_8: { // 0x676B23
            if (!InteriorManager_c::AreAnimsLoaded((int32)(eInteriorGroupType::SHOP))) {
                break;
            }
            ped->Say(CTX_GLOBAL_SHOP_BROWSE);
            return new CTaskSimpleRunAnim{ ANIM_GROUP_INT_SHOP, ANIM_ID_SHOP_SHELF };
        }
        case eInteriorInfoType::UNK_9: { // 0x676BA0
            if (!InteriorManager_c::AreAnimsLoaded((int32)(eInteriorGroupType::SHOP))) {
                break;
            }
            // NOTE: The original checks neither the keeper (empty group slot) nor his task for null
            auto* const keeper = m_Int->m_pGroup->GetPed(0);
            if (notsa::bugfixes::GenericCrashing && !keeper) {
                break;
            }
            auto* const tKeeperTask = keeper->GetTaskManager().GetTaskPrimary(TASK_PRIMARY_DEFAULT);
            auto* const tShopKeeper = notsa::bugfixes::GenericCrashing
                ? notsa::dyn_cast_if_present<CTaskInteriorShopKeeper>(tKeeperTask)
                : notsa::dyn_cast<CTaskInteriorShopKeeper>(tKeeperTask);
            if (!tShopKeeper) {
                break;
            }
            ped->Say(CTX_GLOBAL_SHOP_BUY);
            tShopKeeper->SetStartServeAnim();
            return new CTaskComplexSequence{
                new CTaskSimpleRunAnim{ ANIM_GROUP_INT_SHOP, ANIM_ID_SHOP_PAY }
            };
        }
        case eInteriorInfoType::UNK_10: // 0x676CA0
            return new CTaskSimpleStandStill{ 0, true };
        default:
            break;
        }
    }
    if (m_IntInfo->EntityIgnoredCollision) { // 0x676CDF
        ped->m_pEntityIgnoredCollision = nullptr;
    }
    return nullptr;
}

// 0x675B60
CTask* CTaskInteriorUseInfo::CreateFirstSubTask(CPed* ped) {
    if (!m_IntInfo) {
        return nullptr;
    }
    m_IntInfo->IsInUse = true;
    return new CTaskInteriorGoToInfo{ m_IntInfo, m_Int, m_DoInstantly };
}

// 0x675C00
CTask* CTaskInteriorUseInfo::ControlSubTask(CPed* ped) {
    if (!m_IntInfo) {
        return nullptr;
    }
    if (m_IntInfo->EntityIgnoredCollision) {
        ped->m_pEntityIgnoredCollision = m_IntInfo->EntityIgnoredCollision;
    }
    return m_pSubTask;
}

void CTaskInteriorUseInfo::InjectHooks() {
    RH_ScopedVirtualClass(CTaskInteriorUseInfo, 0x8702e8, 11);
    RH_ScopedCategory("Tasks/TaskTypes/Interior");

    RH_ScopedConstructorInstall(0x675A50, "1", {}, InteriorInfo_t*, Interior_c*, int32, bool);
    RH_ScopedDestructorInstall(0x675A90);

    RH_ScopedVMTInstall(Clone, 0x675AB0);
    RH_ScopedVMTInstall(GetTaskType, 0x675A80);
    RH_ScopedVMTInstall(MakeAbortable, 0x675B30);
    RH_ScopedVMTInstall(CreateNextSubTask, 0x676880);
    RH_ScopedVMTInstall(CreateFirstSubTask, 0x675B60);
    RH_ScopedVMTInstall(ControlSubTask, 0x675C00);
}
