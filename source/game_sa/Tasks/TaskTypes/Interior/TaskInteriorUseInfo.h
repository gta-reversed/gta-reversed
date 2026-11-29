#pragma once

#include "TaskComplex.h"

class CEvent;
class CPed;
struct InteriorInfo_t;
class Interior_c;

class NOTSA_EXPORT_VTABLE CTaskInteriorUseInfo : public CTaskComplex {
public:
    static constexpr auto Type = eTaskType::TASK_INTERIOR_USE_INFO;

    CTaskInteriorUseInfo(InteriorInfo_t* interiorInfo, Interior_c* interior, int32 duration = 0, bool doInstantly = false);
    CTaskInteriorUseInfo(const CTaskInteriorUseInfo&);
    ~CTaskInteriorUseInfo() override;

    CTask*    Clone() const override { return new CTaskInteriorUseInfo{ *this }; }
    eTaskType GetTaskType() const override { return Type; }
    bool      MakeAbortable(CPed* ped, eAbortPriority priority = ABORT_PRIORITY_URGENT, CEvent const* event = nullptr) override;
    CTask*    CreateNextSubTask(CPed* ped) override;
    CTask*    CreateFirstSubTask(CPed* ped) override;
    CTask*    ControlSubTask(CPed* ped) override;

    static void InjectHooks();

private:
    InteriorInfo_t* m_IntInfo{};
    Interior_c*     m_Int{};
    int32           m_Duration{};
    bool            m_DoInstantly{};
};
VALIDATE_SIZE(CTaskInteriorUseInfo, 0x1C);
