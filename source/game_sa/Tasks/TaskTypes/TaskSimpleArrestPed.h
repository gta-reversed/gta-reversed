#pragma once

#include "TaskSimple.h"
#include "Ped.h"

class NOTSA_EXPORT_VTABLE CTaskSimpleArrestPed : public CTaskSimple {
public:
    static constexpr auto Type = TASK_SIMPLE_ARREST_PED;

    CTaskSimpleArrestPed(CPed* ped);
    ~CTaskSimpleArrestPed() override;

    eTaskType GetTaskType() const override { return Type; } // 0x68B680
    CTask* Clone() const override { return new CTaskSimpleArrestPed(m_Ped); } // 0x68CD10
    bool MakeAbortable(CPed* ped, eAbortPriority priority = ABORT_PRIORITY_URGENT, const CEvent* event = nullptr) override;
    bool ProcessPed(CPed*) override;
    void StartAnim(CPed* ped);

private:
    static void FinishAnimArrestPedCB(CAnimBlendAssociation* assoc, void* data);

private:
    CPed::Ref              m_Ped{};
    bool                   m_IsFinished{};
    CAnimBlendAssociation* m_Assoc{};
};
VALIDATE_SIZE(CTaskSimpleArrestPed, 0x14);
extern void CTaskSimpleArrestPed__InjectHooks();
