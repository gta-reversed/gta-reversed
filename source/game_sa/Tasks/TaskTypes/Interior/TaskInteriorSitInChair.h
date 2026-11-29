#pragma once

#include "TaskSimple.h"
#include "TaskTimer.h"

struct InteriorInfo_t;
class CAnimBlendAssociation;
class CPed;
class CEvent;

class NOTSA_EXPORT_VTABLE CTaskInteriorSitInChair : public CTaskSimple {
public:
    static constexpr auto Type = TASK_INTERIOR_SIT_ON_CHAIR;

    CTaskInteriorSitInChair(int32 getOutOfChairInterval, InteriorInfo_t* interiorInfo, bool sitInChairInstantly);
    CTaskInteriorSitInChair(const CTaskInteriorSitInChair&);
    ~CTaskInteriorSitInChair();

    CTask*    Clone() const override { return new CTaskInteriorSitInChair{ *this }; }
    eTaskType GetTaskType() const override { return Type; }
    bool      MakeAbortable(CPed* ped, eAbortPriority priority = ABORT_PRIORITY_URGENT, const CEvent* event = nullptr) override;
    bool      ProcessPed(CPed* ped) override;

private:
    void StartAnim(CPed* ped, AnimationId animId, float blendDelta);

    static void FinishAnimCB(CAnimBlendAssociation* anim, void* data);

public:
    static void InjectHooks();

private:
    int32                  m_GetOutOfChairInterval{};
    InteriorInfo_t*        m_InteriorInfo{};
    bool                   m_SitInChairInstantly{};
    CAnimBlendAssociation* m_Anim{};
    AnimationId            m_PrevAnimId{ ANIM_ID_UNDEFINED };
    CTaskTimer             m_GetOutOfChairTimer{};
    bool                   m_UpdatePedPos{};
    bool                   m_LastAnimHasFinished{};
    bool                   m_TaskAborting{};
};
VALIDATE_SIZE(CTaskInteriorSitInChair, 0x2C);
