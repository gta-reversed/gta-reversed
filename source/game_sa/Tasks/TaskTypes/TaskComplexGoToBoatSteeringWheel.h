#pragma once

#include "Base.h"
#include "TaskComplex.h"
#include "Vehicle.h"

class NOTSA_EXPORT_VTABLE CTaskComplexGoToBoatSteeringWheel : public CTaskComplex {
public:
    static constexpr auto Type = TASK_COMPLEX_GO_TO_BOAT_STEERING_WHEEL;

    explicit CTaskComplexGoToBoatSteeringWheel(CVehicle* vehicle);
    ~CTaskComplexGoToBoatSteeringWheel() override = default;

    eTaskType GetTaskType() const override { return Type; }
    CTask*    Clone() const override { return new CTaskComplexGoToBoatSteeringWheel(m_Vehicle); } // 0x64A350 - NOTE: A fresh task, not a copy
    CTask*    CreateNextSubTask(CPed* ped) override;
    CTask*    CreateFirstSubTask(CPed* ped) override;
    CTask*    ControlSubTask(CPed* ped) override;

    bool HasAchievedPoint() const { return m_HasAchievedPoint; }

    static void InjectHooks();

private:
    CTask* CreateSubTask(eTaskType taskType);
    void   ComputeTargetPos();

private:
    CVector       m_TargetPos{};
    CVehicle::Ref m_Vehicle{};
    bool          m_HasAchievedPoint{};
    uint32        m_FirstSubTaskStartTime{};
};
VALIDATE_SIZE(CTaskComplexGoToBoatSteeringWheel, 0x24);
