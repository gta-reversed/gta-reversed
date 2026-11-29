/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#pragma once

#include "TaskSimple.h"
#include "Vehicle.h"
#include "TaskUtilityLineUpPedWithCar.h"


class NOTSA_EXPORT_VTABLE CTaskSimpleCarSetPedInAsDriver : public CTaskSimple {
public:
    static constexpr auto Type = TASK_SIMPLE_CAR_SET_PED_IN_AS_DRIVER;

    CTaskSimpleCarSetPedInAsDriver(CVehicle* targetVehicle, CTaskUtilityLineUpPedWithCar* lineUpUtility = nullptr);
    CTaskSimpleCarSetPedInAsDriver(CVehicle* targetVehicle, bool warpingInToCar, CTaskUtilityLineUpPedWithCar* lineUpUtility = nullptr);
    CTaskSimpleCarSetPedInAsDriver(const CTaskSimpleCarSetPedInAsDriver&);
    ~CTaskSimpleCarSetPedInAsDriver() override = default;

    eTaskType GetTaskType() const override { return Type; }
    CTask*    Clone() const override { return new CTaskSimpleCarSetPedInAsDriver{ *this }; }
    bool      MakeAbortable(CPed* ped, eAbortPriority priority = ABORT_PRIORITY_URGENT, const CEvent* event = nullptr) override { return false; }
    bool      ProcessPed(CPed* ped) override;

public:
    static void InjectHooks();

public:
    bool                          m_IsFinished{};
    CAnimBlendAssociation*        m_Anim{};
    CVehicle::Ref                 m_TargetVehicle{};
    CTaskUtilityLineUpPedWithCar* m_LineUpUtility{};
    bool                          m_IsWarpingInToCar{};
    uint8                         m_DoorFlagsToClear{};
    uint8                         m_NumGettingInToClear{};
};
VALIDATE_SIZE(CTaskSimpleCarSetPedInAsDriver, 0x1C);
