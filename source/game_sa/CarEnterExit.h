/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#pragma once

#include "Vector.h"

class CPed;
class CVehicle;
class CTask;

class CCarEnterExit {
public:
    static void    AddInCarAnim(const CVehicle* vehicle, CPed* ped, bool asDriver);
    static bool CarHasDoorToClose(const CVehicle* vehicle, int32 doorId);
    static bool CarHasDoorToOpen(const CVehicle* vehicle, int32 doorId);
    static bool    CarHasOpenableDoor(const CVehicle* vehicle, int32 doorId, const CPed* ped);
    static bool CarHasPartiallyOpenDoor(const CVehicle* vehicle, int32 doorId);
    static int32   ComputeDoorFlag(const CVehicle* vehicle, int32 doorId, bool checkVehicleType);
    static int32   ComputeOppositeDoorFlag(const CVehicle* vehicle, int32 doorId, bool checkVehicleType);
    static int32 ComputePassengerIndexFromCarDoor(const CVehicle* vehicle, int32 doorId);
    static CPed* GetPassengerAtCarDoor(const CVehicle* vehicle, int32 doorId); // NOTSA
    static CPed* ComputeSlowJackedPed(const CVehicle* vehicle, int32 doorId);
    static int32   ComputeTargetDoorToEnterAsPassenger(const CVehicle* vehicle, int32 passengerIdx);
    static int32 ComputeTargetDoorToExit(const CVehicle* vehicle, const CPed* ped);
    static bool GetNearestCarDoor(const CPed* ped, const CVehicle* vehicle, CVector& outPos, int32& doorId);
    static bool    GetNearestCarPassengerDoor(const CPed* ped, const CVehicle* vehicle, CVector* outPos, int32* outDoorId, bool checkIfSeatIsOccupied, bool checkIfDoorIsEnterable, bool checkIfRoomToGetIn);
    static CVector GetPositionToOpenCarDoor(const CVehicle* vehicle, int32 doorId);
    static bool IsCarDoorInUse(const CVehicle* vehicle, int32 firstDoorId, int32 secondDoorId);
    static bool IsCarDoorReady(const CVehicle* vehicle, int32 doorId);
    static bool IsCarQuickJackPossible(CVehicle* vehicle, int32 doorId, const CPed* ped);
    static bool IsCarSlowJackRequired(const CVehicle* vehicle, int32 doorId);
    static bool    IsClearToDriveAway(const CVehicle* vehicle);
    static bool IsPathToDoorBlockedByVehicleCollisionModel(const CPed* ped, const CVehicle* vehicle, const CVector& pos);
    static bool    IsPedHealthy(CPed* ped);
    static bool IsPlayerToQuitCarEnter(const CPed* ped, const CVehicle* vehicle, int32 startTime, CTask* task);
    static bool    IsRoomForPedToLeaveCar(const CVehicle* vehicle, int32 doorId, const CVector* offset = nullptr);
    static bool IsVehicleHealthy(const CVehicle* vehicle);
    static bool IsVehicleStealable(const CVehicle* vehicle, const CPed* ped);
    static void MakeUndraggedDriverPedLeaveCar(const CVehicle* vehicle, const CPed* ped);
    static void MakeUndraggedPassengerPedsLeaveCar(const CVehicle* targetVehicle, const CPed* draggedPed, const CPed* ped);
    static void    QuitEnteringCar(CPed* ped, CVehicle* vehicle, int32 doorId, bool carWasBeingJacked);
    static void RemoveCarSitAnim(const CPed* ped);
    static void RemoveGetInAnims(const CPed* ped);
    static void SetAnimOffsetForEnterOrExitVehicle();
    static bool    SetPedInCarDirect(CPed* ped, CVehicle* vehicle, int32 doorId, bool asDriver);

    static void InjectHooks();

public:
    static inline auto& ms_fMaxSpeed_CanDragPedOut            = StaticRef<float>(0x86F104); // 0.1
    static inline auto& ms_fMaxSpeed_PlayerCanDragPedOut      = StaticRef<float>(0x86F108); // 0.2

    static inline auto& ms_bPedOffsetsCalculated              = StaticRef<bool>(0xC18C20);
    static inline auto& ms_vecPedGetUpAnimOffset              = StaticRef<CVector>(0xC18C3C);
    static inline auto& ms_vecPedBedLAnimOffset               = StaticRef<CVector>(0xC18C54);
    static inline auto& ms_vecPedBedRAnimOffset               = StaticRef<CVector>(0xC18C60);
    static inline auto& ms_vecPedDeskAnimOffset               = StaticRef<CVector>(0xC18C6C);
    static inline auto& ms_vecPedChairAnimOffset              = StaticRef<CVector>(0xC18C78);
    static inline auto& ms_vecPedQuickDraggedOutCarAnimOffset = StaticRef<CVector>(0xC18C48);
};
