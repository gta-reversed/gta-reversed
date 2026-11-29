#include "StdInc.h"

#include "TaskSimpleCarSetPedInAsDriver.h"

// 0x6470E0
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle* targetVehicle, CTaskUtilityLineUpPedWithCar* lineUpUtility) :
    m_TargetVehicle{ targetVehicle },
    m_LineUpUtility{ lineUpUtility } {
}

// 0x649E00
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(const CTaskSimpleCarSetPedInAsDriver& o) :
    CTaskSimpleCarSetPedInAsDriver{ o.m_TargetVehicle, o.m_LineUpUtility } {
    m_IsWarpingInToCar    = o.m_IsWarpingInToCar;
    m_DoorFlagsToClear    = o.m_DoorFlagsToClear;
    m_NumGettingInToClear = o.m_NumGettingInToClear;
}

// notsa
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle* targetVehicle, bool warpingInToCar, CTaskUtilityLineUpPedWithCar* utility) : // NOTSA
    CTaskSimpleCarSetPedInAsDriver{ targetVehicle, utility } {
    m_IsWarpingInToCar = warpingInToCar;
}

// 0x64B950
bool CTaskSimpleCarSetPedInAsDriver::ProcessPed(CPed* ped) {
    return plugin::CallMethodAndReturn<bool, 0x64B950, CTask*, CPed*>(this, ped);
}

void CTaskSimpleCarSetPedInAsDriver::InjectHooks() {
    RH_ScopedVirtualClass(CTaskSimpleCarSetPedInAsDriver, 0x86ee28, 9);
    RH_ScopedCategory("Tasks/TaskTypes");

    RH_ScopedConstructorInstall(0x6470E0, "1", {}, CVehicle*, CTaskUtilityLineUpPedWithCar*);
    RH_ScopedDestructorInstall(0x647170);

    RH_ScopedVMTInstall(Clone, 0x649E00);
    RH_ScopedVMTInstall(GetTaskType, 0x647150);
    RH_ScopedVMTInstall(MakeAbortable, 0x647160);
    RH_ScopedVMTInstall(ProcessPed, 0x64B950, { .Reversed = false });
}
