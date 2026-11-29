#include "StdInc.h"

#include "PedStats.h"
#include "CarEnterExit.h"
#include <reversiblebugfixes/Bugs.hpp>
#include "TaskSimpleCarSetPedInAsDriver.h"
#include "TaskComplexCarDriveWander.h"
#include "TaskSimpleCarSetPedInAsPassenger.h"
#include "Events/EventPedEnteredMyVehicle.h"

void CCarEnterExit::InjectHooks() {
    RH_ScopedClass(CCarEnterExit);
    RH_ScopedCategoryGlobal();

    RH_ScopedInstall(AddInCarAnim, 0x64F720);
    RH_ScopedInstall(CarHasDoorToClose, 0x64EE10);
    RH_ScopedInstall(CarHasDoorToOpen, 0x64EDD0);
    RH_ScopedInstall(CarHasOpenableDoor, 0x64EE50);
    RH_ScopedInstall(CarHasPartiallyOpenDoor, 0x64EE70);
    RH_ScopedInstall(ComputeDoorFlag, 0x64E550);
    RH_ScopedInstall(ComputeOppositeDoorFlag, 0x64E610);
    RH_ScopedInstall(ComputePassengerIndexFromCarDoor, 0x64F1E0);
    RH_ScopedInstall(ComputeSlowJackedPed, 0x64F070);
    RH_ScopedInstall(ComputeTargetDoorToEnterAsPassenger, 0x64F190);
    RH_ScopedInstall(ComputeTargetDoorToExit, 0x64F110);
    RH_ScopedInstall(GetNearestCarDoor, 0x6528F0);
    RH_ScopedInstall(GetNearestCarPassengerDoor, 0x650BB0);
    RH_ScopedInstall(GetPositionToOpenCarDoor, 0x64E740);
    RH_ScopedInstall(IsCarDoorInUse, 0x64EC90);
    RH_ScopedInstall(IsCarDoorReady, 0x64ED90);
    RH_ScopedInstall(IsCarQuickJackPossible, 0x64EF00);
    RH_ScopedInstall(IsCarSlowJackRequired, 0x64EF70);
    RH_ScopedInstall(IsClearToDriveAway, 0x6509B0);
    RH_ScopedInstall(IsPathToDoorBlockedByVehicleCollisionModel, 0x651210);
    RH_ScopedInstall(IsPedHealthy, 0x64EEE0);
    RH_ScopedInstall(IsPlayerToQuitCarEnter, 0x64F240);
    RH_ScopedInstall(IsRoomForPedToLeaveCar, 0x6504C0);
    RH_ScopedInstall(IsVehicleHealthy, 0x64EEC0);
    RH_ScopedInstall(IsVehicleStealable, 0x6510D0);
    RH_ScopedInstall(MakeUndraggedDriverPedLeaveCar, 0x64F600);
    RH_ScopedInstall(MakeUndraggedPassengerPedsLeaveCar, 0x64F540);
    RH_ScopedInstall(QuitEnteringCar, 0x650130);
    RH_ScopedInstall(RemoveCarSitAnim, 0x64F680);
    RH_ScopedInstall(RemoveGetInAnims, 0x64F6E0);
    RH_ScopedInstall(SetAnimOffsetForEnterOrExitVehicle, 0x64F860);
    RH_ScopedInstall(SetPedInCarDirect, 0x650280);
}

// 0x64F720
void CCarEnterExit::AddInCarAnim(const CVehicle* vehicle, CPed* ped, bool asDriver) {
    const auto [grpId, animId] = [&]() -> std::pair<AssocGroupId, AnimationId> {
        if (asDriver) { // Inverted
            if (const auto data = const_cast<CVehicle*>(vehicle)->GetRideAnimData()) {
                return { data->AnimGroup, ANIM_ID_BIKE_RIDE };
            } else if (vehicle->IsBoat()) {
                if (vehicle->m_pHandlingData->m_bSitInBoat) {
                    return { ANIM_GROUP_DEFAULT, ANIM_ID_DRIVE_BOAT };
                }
            } else if (vehicle->vehicleFlags.bLowVehicle) {
                return { ANIM_GROUP_DEFAULT, ANIM_ID_CAR_LSIT };
            }

            return { ANIM_GROUP_DEFAULT, ANIM_ID_CAR_SIT };
        } else {
            if (const auto data = const_cast<CVehicle*>(vehicle)->GetRideAnimData()) {
                return { data->AnimGroup, ANIM_ID_BIKE_RIDE };
            } else if (vehicle->vehicleFlags.bLowVehicle) {
                return { ANIM_GROUP_DEFAULT, ANIM_ID_CAR_SITPLO };
            }

            return { ANIM_GROUP_DEFAULT, ANIM_ID_CAR_SITP };
        }
    }();
    CAnimManager::BlendAnimation(ped->GetRpClump(), grpId, animId, 1000.f);
    ped->StopNonPartialAnims();
}

// 0x64EE10
bool CCarEnterExit::CarHasDoorToClose(const CVehicle* vehicle, int32 doorId) {
    auto& veh = const_cast<CVehicle&>(*vehicle);
    return !veh.IsDoorMissingU32(doorId) && !veh.IsDoorClosedU32(doorId);
}

// 0x64EDD0
bool CCarEnterExit::CarHasDoorToOpen(const CVehicle* vehicle, int32 doorId) {
    auto& veh = const_cast<CVehicle&>(*vehicle);
    return !veh.IsDoorMissingU32((uint32)doorId) && !veh.IsDoorFullyOpenU32((uint32)doorId);
}

// 0x64EE50
bool CCarEnterExit::CarHasOpenableDoor(const CVehicle* vehicle, int32 doorId, const CPed* ped) {
    return vehicle->CanPedOpenLocks(ped);
}

// 0x64EE70
bool CCarEnterExit::CarHasPartiallyOpenDoor(const CVehicle* vehicle, int32 doorId) {
    auto& veh = const_cast<CVehicle&>(*vehicle); // TODO: Fix
    return !veh.IsDoorMissingU32((uint32)doorId)
        && !veh.IsDoorFullyOpenU32((uint32)doorId)
        && !veh.IsDoorClosedU32((uint32)doorId);
}

// 0x64E550
int32 CCarEnterExit::ComputeDoorFlag(const CVehicle* vehicle, int32 doorId, bool checkVehicleType) {
    if (checkVehicleType && (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats)) {
        switch (doorId) {
        case 8:
        case 10:
        case 18: return 5;
        case 9:
        case 11: return 10;
        default: NOTSA_UNREACHABLE(); // Originally `return 0`
        }
    } else {
        switch (doorId) {
        case 8:  return 4;
        case 9:  return 8;
        case 10:
        case 18: return 1;
        case 11: return 2;
        default: NOTSA_UNREACHABLE(); // Originally `return 0`
        }
    }
}

// 0x64E610
int32 CCarEnterExit::ComputeOppositeDoorFlag(const CVehicle* vehicle, int32 doorId, bool bCheckVehicleType) {
    if (bCheckVehicleType && (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats)) {
        switch (doorId) {
        case 8:
        case 10:
        case 18: return 5;
        case 9:
        case 11: return 10;
        default: NOTSA_UNREACHABLE(); // Originally `return 0`
        }
    } else {
        switch (doorId) {
        case 8: return 1;
        case 9: return 2;
        case 10:
        case 18: return 4;
        case 11: return 8;
        default: NOTSA_UNREACHABLE(); // Originally `return 0`
        }
    }
}

// 0x64F1E0
int32 CCarEnterExit::ComputePassengerIndexFromCarDoor(const CVehicle* vehicle, int32 doorId) {
    if (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats) {
        switch (doorId) {
        case 9:
        case 11:
            return 0;
        default:
            return -1;
        }
    }

    switch (doorId) {
    case 8:
        return 0;
    case 9:
        return 2;
    case 11:
        return 1;
    default:
        return -1;
    }
}

// NOTSA - The passenger in the seat that's entered through the given door
CPed* CCarEnterExit::GetPassengerAtCarDoor(const CVehicle* vehicle, int32 doorId) {
    const auto psgrIdx = ComputePassengerIndexFromCarDoor(vehicle, doorId);
    if (psgrIdx == -1) {
        // BUG: The original indexes `m_apPassengers` with the result unchecked. If the door has no passenger seat (e.g. door 8 on a bike,
        //      or seat 0 ("any seat") for `CTaskComplexEnterCarAsPassengerTimed`) that reads `m_apPassengers[-1]`, which is `m_pDriver`,
        //      the member right before it. At least for bikes that's what R* intended anyway (See `ComputeSlowJackedPed`).
        return notsa::bugfixes::CCarEnterExit_GetPassengerAtCarDoor_NoPassengerSeat
            ? vehicle->m_pDriver
            : vehicle->m_apPassengers.data()[psgrIdx];
    }
    return vehicle->m_apPassengers[psgrIdx];
}

// 0x64F070
CPed* CCarEnterExit::ComputeSlowJackedPed(const CVehicle* vehicle, int32 doorId) {
    if (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats) {
        switch (doorId) {
        case 8:
        case 10:
        case 18:
            return vehicle->m_pDriver;
        case 9:
        case 11:
            return vehicle->m_apPassengers[0];
        default:
            return nullptr;
        }
    }

    switch (doorId) {
    case 8:
        return vehicle->m_apPassengers[0];
    case 9:
        return vehicle->m_apPassengers[2];
    case 10:
        return vehicle->m_pDriver;
    case 11:
        return vehicle->m_apPassengers[1];
    default:
        return nullptr;
    }
}

// 0x64F190
int32 CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(const CVehicle* vehicle, int32 passengerIdx) {
    if (vehicle->vehicleFlags.bIsBus) {
        return 8;
    }

    switch (passengerIdx) {
    case 0:
        return (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats) ? 11 : 8; // Inverted condition
    case 1:
        return 11;
    case 2:
        return 9;
    default:
        return -1;
    }
}

// 0x64F110
int32 CCarEnterExit::ComputeTargetDoorToExit(const CVehicle* vehicle, const CPed* ped) {
    if (vehicle->m_pDriver == ped) {
        return 10;
    }

    // Theoritically the rest here is the same as `ComputeTargetDoorToEnterAsPassenger`
    // but I'm not quite sure, as in that function they just check `bIsBus`, while here they check the anim groups
    // So, using the below switch I make sure the theory is right.
    switch (vehicle->GetAnimGroupId()) {
    case ANIM_GROUP_COACHCARANIMS:
    case ANIM_GROUP_BUSCARANIMS:
        assert(vehicle->vehicleFlags.bIsBus);
    }

    if (const auto optIndex = vehicle->GetPassengerIndex(ped)) {
        return ComputeTargetDoorToEnterAsPassenger(vehicle, *optIndex);
    }

    return -1;
}

// 0x6528F0
bool CCarEnterExit::GetNearestCarDoor(const CPed* ped, const CVehicle* vehicle, CVector& outPos, int32& doorId) {
    auto driverDraggedOutOffset = vehicle->m_pDriver ? &ms_vecPedQuickDraggedOutCarAnimOffset : nullptr;
    auto psgrDraggedOutOffset   = vehicle->HasPassengerAtSeat(0) ? &ms_vecPedQuickDraggedOutCarAnimOffset : nullptr;

    if ((vehicle->IsBike() && !vehicle->IsSubBMX()) || vehicle->IsSubQuad()) {
        driverDraggedOutOffset = nullptr;
        psgrDraggedOutOffset = nullptr;

        if (ped->GetTaskManager().GetActiveTask()->GetTaskType() != TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) {
            if (std::abs(vehicle->GetRight().z) < 0.1f) { // Isn't on it's side
                // Check if ped is 30 degrees to the left of the vehicle
                // Original code used atan and whatnot, but this achieves the same result
                if (DotProduct2D(vehicle->GetRight(), ped->GetForward()) > 0 // On the left
                 && DotProduct2D(vehicle->GetForward(), ped->GetForward()) > std::cos(PI / 6.f)
                ) {
                    if ((ped->IsPlayer() && ped->GetPlayerData()->m_fMoveBlendRatio > 1.5f && doorId == 0) 
                    || (!ped->IsPlayer() && ped->m_nPedType != PED_TYPE_COP && ped->m_nMoveState == PEDMOVE_RUN && ped->m_pStats->m_nTemper > 65 && doorId == 0)
                    ) {
                        // 18 here is probably either from eBikeNodes or eQuadNodes, not sure?
                        if (IsRoomForPedToLeaveCar(vehicle, 18)) {
                            doorId = 18;
                            outPos = GetPositionToOpenCarDoor(vehicle, 18);
                            return true;
                        }
                    }
                }
            }
        }
    } else if (vehicle->vehicleFlags.bIsBus || vehicle->vehicleFlags.bLowVehicle) {
        driverDraggedOutOffset = nullptr;
        psgrDraggedOutOffset = nullptr;
    }


    const auto posDoorFLeft = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_LF);
    const auto posDoorFRight = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_RF);

    CVector2D pedPos2D = ped->GetPosition();
    CVector2D dir2DToDoorFLeft = posDoorFLeft - pedPos2D, dir2DToDoorFRight = posDoorFRight - pedPos2D;

    if (vehicle->m_pVehicleBeingTowed) {
        if (dir2DToDoorFLeft.SquaredMagnitude() < dir2DToDoorFRight.SquaredMagnitude()) {
            if (IsPathToDoorBlockedByVehicleCollisionModel(ped, vehicle, posDoorFRight)) {
                dir2DToDoorFRight = { 999.90002f, 999.90002f };
            } else if (IsPathToDoorBlockedByVehicleCollisionModel(ped, vehicle, posDoorFLeft)) {
                dir2DToDoorFLeft = { 999.90002f, 999.90002f };
            }
        }
    }

    if (vehicle->m_pHandlingData->m_bForceDoorCheck && vehicle->IsAutomobile()) {
        const auto aut = static_cast<const CAutomobile*>(vehicle);

        if (aut->m_aCarNodes[CAR_DOOR_RF]) { // Inverted
            if (!aut->m_aCarNodes[CAR_DOOR_LF]) {
                if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, driverDraggedOutOffset)) {
                    doorId = CAR_DOOR_RF;
                    outPos = posDoorFRight;
                    return true;
                }
            }
        } else {
            if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, driverDraggedOutOffset)) {
                doorId = CAR_DOOR_LF;
                outPos = posDoorFLeft;
                return true;
            }
        }

        return false;
    }

    if (doorId != CAR_NODE_NONE && IsRoomForPedToLeaveCar(vehicle, doorId, driverDraggedOutOffset)) {
        switch (doorId) {
        case CAR_DOOR_LF: {
            doorId = CAR_DOOR_LF;
            outPos = posDoorFLeft;
            return true;
        }
        case CAR_DOOR_RF: {
            doorId = CAR_DOOR_RF;
            outPos = posDoorFRight;
            return true;
        }
        default:
            return false;
        }
    }

    if (!vehicle->m_pDriver
    || (!CPedGroups::AreInSameGroup(ped, vehicle->m_pDriver) && !vehicle->m_pDriver->bDontDragMeOutCar)
    ) {
        if (vehicle->vehicleFlags.bIsBus
         || dir2DToDoorFRight.SquaredMagnitude() > dir2DToDoorFLeft.SquaredMagnitude()
        ) {
            if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, driverDraggedOutOffset)) {
                doorId = CAR_DOOR_LF;
                outPos = posDoorFLeft;
                return true;
            }
            if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, driverDraggedOutOffset)) {
                doorId = CAR_DOOR_RF;
                outPos = posDoorFRight;
                return true;
            }
        } else {
            if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, driverDraggedOutOffset)) {
                if ((
                        vehicle->HasPassengerAtSeat(0)
                        && !vehicle->IsBike()
                        && !vehicle->m_pHandlingData->m_bTandemSeats
                        && (CPedGroups::AreInSameGroup(vehicle->m_apPassengers[0], ped) || vehicle->m_apPassengers[0]->bDontDragMeOutCar || vehicle->IsMissionVehicle())
                        && IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, driverDraggedOutOffset)
                    ) || (
                        vehicle->m_nGettingInFlags & 4
                        && IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, driverDraggedOutOffset)
                    )
                ) {
                    doorId = CAR_DOOR_LF;
                    outPos = posDoorFLeft;
                    return true;
                } else {
                    doorId = CAR_DOOR_RF;
                    outPos = posDoorFRight;
                    return true;
                }
            }

            if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, driverDraggedOutOffset)) {
                doorId = CAR_DOOR_LF;
                outPos = posDoorFLeft;
                return true;
            }
        }
    }
    return false;
}

// 0x650BB0
bool CCarEnterExit::GetNearestCarPassengerDoor(const CPed* ped, const CVehicle* vehicle, CVector* outPos, int32* outDoorId, bool checkIfSeatIsOccupied, bool checkIfDoorIsEnterable, bool checkIfRoomToGetIn) {
    const auto CanUseDoor = [&](int32 doorId, int32 seat) {
        if (seat != -1 && checkIfSeatIsOccupied && vehicle->HasPassengerAtSeat(seat)) {
            return false;
        }
        if (checkIfDoorIsEnterable && (vehicle->m_nGettingInFlags & ComputeDoorFlag(vehicle, doorId, false))) {
            return false;
        }
        return !checkIfRoomToGetIn || IsRoomForPedToLeaveCar(vehicle, doorId);
    };

    if (notsa::contains({ ANIM_GROUP_COACHCARANIMS, ANIM_GROUP_BUSCARANIMS }, vehicle->GetAnimGroupId())) { // 0x65105F
        if (!CanUseDoor(TARGET_DOOR_FRONT_RIGHT, -1)) {
            return false;
        }
        *outPos    = GetPositionToOpenCarDoor(vehicle, TARGET_DOOR_FRONT_RIGHT);
        *outDoorId = TARGET_DOOR_FRONT_RIGHT;
        return true;
    }

    struct Door {
        eTargetDoor Id{};
        CVector     Pos{}; // NOTE: Left uninitialized by the original if the door can't be used
        float       DistSq{ 2.f * sq(999.f) };
    };
    std::array<Door, 3> doors{
        { { TARGET_DOOR_FRONT_RIGHT }, { TARGET_DOOR_REAR_LEFT }, { TARGET_DOOR_REAR_RIGHT } }
    };
    auto& [frontRight, rearLeft, rearRight] = doors;

    bool       found{};
    const auto TryDoor = [&](Door& door, int32 seat) {
        if (!CanUseDoor(door.Id, seat)) {
            return;
        }
        door.Pos    = GetPositionToOpenCarDoor(vehicle, door.Id);
        door.DistSq = (CVector2D{ door.Pos } - CVector2D{ ped->GetPosition() }).SquaredMagnitude();
        found       = true;
    };

    if (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats) { // 0x650CDD
        TryDoor(rearLeft, 0);
        TryDoor(rearRight, 0);
    } else {
        TryDoor(frontRight, 0);
    }

    if (vehicle->GetVehicleModelInfo()->GetNumDoors() > 2) { // 0x650E05
        const auto HasDoorNode = [vehicle](eCarNodes node) {
            return !vehicle->m_pHandlingData->m_bForceDoorCheck || (vehicle->IsAutomobile() && vehicle->AsAutomobile()->m_aCarNodes[node]);
        };
        if (HasDoorNode(CAR_DOOR_LR)) {
            TryDoor(rearLeft, 1);
        }
        if (HasDoorNode(CAR_DOOR_RR)) {
            TryDoor(rearRight, 2);
        }
    }

    // The first closest one, in the order front right, rear left, rear right (Front right even if none was found)
    const auto& closest = *rng::min_element(doors, {}, &Door::DistSq);
    *outPos             = closest.Pos;
    *outDoorId          = closest.Id;
    return found;
}

// 0x64E740
CVector CCarEnterExit::GetPositionToOpenCarDoor(const CVehicle* vehicle, int32 doorId) {
    auto* const mi          = vehicle->GetVehicleModelInfo();
    const auto  isRearDoor  = doorId == TARGET_DOOR_REAR_LEFT || doorId == TARGET_DOOR_REAR_RIGHT;
    const auto  isRightDoor = doorId == TARGET_DOOR_FRONT_RIGHT || doorId == TARGET_DOOR_REAR_RIGHT;
    const auto& vehMat      = *vehicle->m_matrix;
    auto&       animGroup   = vehicle->GetAnimGroup();

    if (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats) { // 0x64EA16
        if (doorId == TARGET_DOOR_UNK) {
            const auto  offset  = animGroup.ComputeAnimDoorOffsets(ENTER_BIKE_FRONT);
            const auto& seatPos = mi->GetFrontSeatPosn();
            return vehMat.TransformPoint({ seatPos.x - offset.x, seatPos.y + offset.y, seatPos.z - offset.z });
        }

        auto offset = animGroup.ComputeAnimDoorOffsets(ENTER_FRONT);
        if (isRightDoor) {
            offset.x = -offset.x;
        }
        CVector seatPos = isRearDoor ? mi->GetBackSeatPosn() : mi->GetFrontSeatPosn();
        if (vehicle->IsBike()) { // 0x64EB8A
            CVector out;
            const_cast<CVehicle*>(vehicle)->AsBike()->GetCorrectedWorldDoorPosition(out, offset, seatPos);
            return out;
        }
        seatPos.x += isRightDoor ? vehicle->m_pHandlingData->m_fSeatOffsetDistance : -vehicle->m_pHandlingData->m_fSeatOffsetDistance;
        return vehMat.TransformPoint(seatPos - offset);
    }

    // NOTE/BUG: The original compares the vehicle anim group index (0-29) with `ANIM_GROUP_VANCARANIMS` (101) here (0x64E77B), so this is never true
    const auto seatOffsetDist = vehicle->m_pHandlingData->m_nAnimGroup == ANIM_GROUP_VANCARANIMS && isRearDoor
        ? 0.f
        : vehicle->m_pHandlingData->m_fSeatOffsetDistance;

    auto localPos             = [&]() -> CVector {
        switch (doorId) {
        case TARGET_DOOR_FRONT_RIGHT: // 0x64E851
        case TARGET_DOOR_REAR_RIGHT:  // 0x64E89D
        case TARGET_DOOR_DRIVER:      // 0x64E81E
        case TARGET_DOOR_REAR_LEFT:   { // 0x64E873
            const auto  offset  = animGroup.ComputeAnimDoorOffsets(isRearDoor ? ENTER_REAR : ENTER_FRONT);
            const auto& seatPos = isRearDoor ? mi->GetBackSeatPosn() : mi->GetFrontSeatPosn();
            const auto  seatX   = seatPos.x + seatOffsetDist;
            return {
                isRightDoor ? seatX + offset.x : -seatX - offset.x,
                seatPos.y - offset.y,
                seatPos.z - offset.z
            };
        }
        default: // 0x64E8CB
            // NOTE: The original also computes an anim door offset here (`ENTER_BIKE_FRONT` for door 18, an uninitialized index for the rest), but doesn't use it
            return mi->GetFrontSeatPosn();
        }
    }();
    if (vehicle->IsSubMonsterTruck() || (vehicle->m_pHandlingData->m_bIsBig && !vehicle->IsSubPlane())) { // 0x64E94F
        localPos.z = 0.95f - const_cast<CVehicle*>(vehicle)->GetHeightAboveRoad();
    }
    return vehMat.TransformPoint(localPos);
}

// 0x64EC90
bool CCarEnterExit::IsCarDoorInUse(const CVehicle* vehicle, int32 firstDoorId, int32 secondDoorId) {
    const auto CheckIsDoorInUse = [vehicle](int32 door) {
        const auto CheckInOutFlags = [vehicle](uint32 n) {
            const auto flag = 1 << n;
            return (flag & vehicle->m_nGettingInFlags) || (flag & vehicle->m_nGettingOutFlags);
        };
        switch (door) {
        case 8: return CheckInOutFlags(2);
        case 9: return CheckInOutFlags(3);
        case 10:
        case 18: return CheckInOutFlags(0);
        case 11: return CheckInOutFlags(1);
        default: return false;
        }
    };
    return CheckIsDoorInUse(firstDoorId) || CheckIsDoorInUse(secondDoorId);
}

// 0x64ED90
bool CCarEnterExit::IsCarDoorReady(const CVehicle* vehicle, int32 doorId) {
    // TODO: Make IsDoorReadyU32 a const member function to avoid const_cast
    auto& veh = const_cast<CVehicle&>(*vehicle); // TODO: Fix
    return veh.IsDoorReadyU32((uint32)doorId)
        || veh.IsDoorFullyOpenU32((uint32)doorId);
}

// 0x64EF00
bool CCarEnterExit::IsCarQuickJackPossible(CVehicle* vehicle, int32 doorId, const CPed* ped) {
    // I think doorId 10 is the driver's door
    //if (doorId == 10 && vehicle->IsAutomobile() && !vehicle->IsDoorMissingU32(doorId) && vehicle->IsDoorClosedU32(doorId)) {
    //    // This does *nothing* - I tried `return vehicle->CanPedOpenLocks(ped);` but that just breaks everything.
    //    // Basically, returning anything but `false` from here breaks the code (in `CTaskComplexEnterCar`)
    //    vehicle->CanPedOpenLocks(ped); 
    //}
    return false;
}

// 0x64EF70
bool CCarEnterExit::IsCarSlowJackRequired(const CVehicle* vehicle, int32 doorId) {
    if (vehicle->IsBike() || (vehicle->m_pHandlingData->m_bTandemSeats)) {
        switch (doorId) {
        case 8:
        case 10:
        case 18:
            return vehicle->HasDriver();
        case 9:
        case 11:
            return vehicle->HasPassengerAtSeat(0);
        default:
            return false;
        }
    }

    int group = vehicle->GetAnimGroupId();
    if (group == ANIM_GROUP_COACHCARANIMS || group == ANIM_GROUP_BUSCARANIMS) {
        switch (doorId) {
        case 8:
            return false;
        case 10:
            return vehicle->HasDriver();
        }
    } else {
        switch (doorId) {
        case 8:
            return vehicle->HasPassengerAtSeat(0);
        case 9:
            return vehicle->HasPassengerAtSeat(2);
        case 10:
            return vehicle->HasDriver();
        case 11:
            return vehicle->HasPassengerAtSeat(1);
        default:
            return false;
        }
    }
    return false;
}

// 0x6509B0
bool CCarEnterExit::IsClearToDriveAway(const CVehicle* vehicle) {
    const auto& vehPos = vehicle->GetPosition();
    const auto  bbSizeY = vehicle->GetColModel()->GetBoundingBox().GetSize().y;
    CEntity* hitEntity{};
    CColPoint hitCP{};
    return !CWorld::ProcessLineOfSight(vehPos + vehicle->GetForward() * bbSizeY, vehPos, hitCP, hitEntity, true, true, false, false, false, true, true, false) || hitEntity == vehicle;
}

// 0x651210
bool CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(const CPed* ped, const CVehicle* vehicle, const CVector& pos) {
    if (vehicle->GetModelIndex() == eModelID::MODEL_AT400) {
        return false;
    }

    const auto vehMatInv = Invert(*vehicle->m_matrix);
    const CColLine line{
        vehMatInv.TransformPoint(ped->GetPosition()),
        vehMatInv.TransformPoint(pos)
    };

    for (const auto& sp : vehicle->GetColModel()->GetData()->GetSpheres()) {
        if (CCollision::TestLineSphere(line, sp)) {
            return false;
        }
    }

    return true;
}

// 0x64EEE0
bool CCarEnterExit::IsPedHealthy(CPed* ped) {
    return ped->m_fHealth > 0.f;
}

// 0x64F240
bool CCarEnterExit::IsPlayerToQuitCarEnter(const CPed* ped, const CVehicle* vehicle, int32 startTime, CTask* task) {
    auto* const pad = const_cast<CPed*>(ped)->AsPlayer()->GetPadFromPlayer();

    // Heading pointing away from the car on the ped's side
    const auto GetHeadingAwayFromCar = [&] {
        const auto vehHeading = vehicle->GetHeading();
        const auto heading    = (ped->GetPosition() - vehicle->GetPosition()).Dot(vehicle->GetRight()) > 0.f
            ? vehHeading + HALF_PI
            : vehHeading - HALF_PI;
        return CGeneral::LimitRadianAngle(vehicle->GetUp().z < 0.f ? heading + PI : heading); // NOTE: The original wraps it by hand, keeping exactly +PI
    };
    const auto [quitHeading, canQuitWithAttack] = [&]() -> std::pair<float, bool> {
        switch (task ? task->GetTaskType() : TASK_INVALID) {
        case TASK_SIMPLE_STAND_STILL:
        case TASK_COMPLEX_FALL_AND_GET_UP:
        case TASK_SIMPLE_CAR_ALIGN:
        case TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_INSIDE:
        case TASK_SIMPLE_CAR_GET_IN:
        case TASK_SIMPLE_CAR_SHUFFLE:
        case TASK_SIMPLE_CAR_SET_PED_IN_AS_DRIVER:
        case TASK_SIMPLE_CAR_SET_PED_OUT:
        case TASK_SIMPLE_WAIT_UNTIL_PED_OUT_CAR:
            return { GetHeadingAwayFromCar(), false };
        case TASK_COMPLEX_LEAVE_CAR:
        case TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE:
        case TASK_SIMPLE_CAR_OPEN_LOCKED_DOOR_FROM_OUTSIDE:
        case TASK_SIMPLE_BIKE_PICK_UP:
        case TASK_SIMPLE_CAR_QUICK_DRAG_PED_OUT:
        case TASK_SIMPLE_CAR_SLOW_DRAG_PED_OUT:
            return { GetHeadingAwayFromCar(), true };
        default: // 0x64F3DB
            return { ped->m_fCurrentRotation, false };
        }
    }();

    if (vehicle->m_pFire) {
        return true;
    }
    if (pad->DisablePlayerControls) {
        return false;
    }
    if (canQuitWithAttack) {
        if (pad->MeleeAttackJustDown(false)) {
            return true;
        }
    } else if (CTimer::GetTimeInMS() - (uint32)startTime <= 500) {
        return false;
    }

    // Has the player pushed the stick away from the car?
    const CVector2D stick{ (float)pad->GetPedWalkLeftRight(), (float)-pad->GetPedWalkUpDown() };
    const auto      stickHeading = [&] {
        const auto heading = stick.Heading() - TheCamera.m_fOrientation;
        if (heading > quitHeading + PI) {
            return heading - TWO_PI;
        }
        if (heading < quitHeading - PI) {
            return heading + TWO_PI;
        }
        return heading;
    }();
    return stick.SquaredMagnitude() > sq(0.75f * 128.f) && std::abs(stickHeading - quitHeading) > FRAC_PI_4;
}

// 0x6504C0
bool CCarEnterExit::IsRoomForPedToLeaveCar(const CVehicle* vehicle, int32 doorId, const CVector* offset) {
    constexpr float PED_RADIUS = 0.35f;

    if (!vehicle->IsBike() && !vehicle->m_pHandlingData->m_bTandemSeats) {
        switch (doorId) {
        case TARGET_DOOR_FRONT_RIGHT:
        case TARGET_DOOR_REAR_RIGHT:
        case TARGET_DOOR_DRIVER:
        case TARGET_DOOR_REAR_LEFT:
            break;
        default: // 0x650947
            return false;
        }
    }

    auto* const mi     = vehicle->GetVehicleModelInfo();
    const auto& vehMat = *vehicle->m_matrix;

    CVector seatPos    = doorId == TARGET_DOOR_REAR_LEFT || doorId == TARGET_DOOR_REAR_RIGHT
        ? mi->GetBackSeatPosn()
        : mi->GetFrontSeatPosn();
    if (doorId == TARGET_DOOR_DRIVER || doorId == TARGET_DOOR_REAR_LEFT) { // 0x65062A
        seatPos.x = -seatPos.x;
    }
    seatPos         = vehMat.TransformPoint(seatPos);

    CVector doorPos = GetPositionToOpenCarDoor(vehicle, doorId);
    if (offset) { // 0x650689
        const auto isRightDoor = doorId == TARGET_DOOR_FRONT_RIGHT || doorId == TARGET_DOOR_REAR_RIGHT;
        doorPos += vehMat.TransformVector({ isRightDoor ? -offset->x : offset->x, offset->y, offset->z });
    }
    if (vehMat.GetUp().z < 0.f) { // 0x6506FF
        seatPos.z += 0.5f;
        doorPos.z += 0.5f;
    }

    // Line from the seat to the door (and a bit further for cars)
    const auto lineEnd = [&] {
        if (vehicle->IsBike()) { // 0x65074D
            const CVector end{ doorPos.x, doorPos.y, doorPos.z + 0.2f };
            doorPos.z = end.z + PED_RADIUS;
            return end;
        }
        const CVector2D seatToDoor = CVector2D{ doorPos } - CVector2D{ seatPos };
        const auto      dist       = seatToDoor.Magnitude();
        return CVector{ CVector2D{ seatPos } + seatToDoor * ((PED_RADIUS + dist) / dist), doorPos.z };
    }();
    if (!CWorld::GetIsLineOfSightClear(seatPos, lineEnd, true, false, false, true, false, false, false)) {
        return false;
    }

    if (auto* const hitEntity = CWorld::TestSphereAgainstWorld(doorPos, PED_RADIUS, vehicle, !vehicle->IsTrain(), true, false, true, false, false)) { // 0x65085C
        const auto isTugStairsOfAT400 = hitEntity->GetModelId() == MODEL_TUGSTAIR && vehicle->GetModelId() == MODEL_AT400;
        if (!isTugStairsOfAT400 && hitEntity != vehicle->m_pAttachedTo) {
            return false;
        }
    }

    // Check if there's enough room between the ground and the roof above the door
    CColPoint cp{};
    CEntity*  hitEntity{};
    if (CWorld::ProcessVerticalLine(doorPos, 1000.f, cp, hitEntity, true, false, false, true, false, false, nullptr)) { // 0x6508A9
        if (cp.m_vecPoint.z > doorPos.z && doorPos.z + 0.6f > cp.m_vecPoint.z) {
            return false;
        }
    }
    const auto IsGroundBelowRoof = [roofZ = cp.m_vecPoint.z](float groundZ) { // `roofZ` is 0 if there's no roof
        return roofZ == 0.f || roofZ >= groundZ;
    };
    if (vehicle->IsBoat() || notsa::contains({ MODEL_SKIMMER, MODEL_VORTEX, MODEL_SEASPAR, MODEL_LEVIATHN }, vehicle->GetModelId())) { // 0x6508E4
        // NOTE: The original uses the roof - 1 as the ground, so this is always true
        return IsGroundBelowRoof(cp.m_vecPoint.z - 1.f);
    }
    if (!CWorld::ProcessVerticalLine(doorPos, -1000.f, cp, hitEntity, true, false, false, true, false, false, nullptr)) { // 0x650932
        return false;
    }
    return IsGroundBelowRoof(cp.m_vecPoint.z);
}

// 0x64EEC0
bool CCarEnterExit::IsVehicleHealthy(const CVehicle* vehicle) {
    return vehicle->GetStatus() != STATUS_WRECKED;
}

// 0x6510D0
bool CCarEnterExit::IsVehicleStealable(const CVehicle* vehicle, const CPed* ped) {
    switch (vehicle->m_nVehicleSubType) {
    case VEHICLE_TYPE_PLANE:
    case VEHICLE_TYPE_HELI:
        return false;
    }

    switch (vehicle->m_nVehicleType) {
    case VEHICLE_TYPE_AUTOMOBILE:
    case VEHICLE_TYPE_BIKE:
        break;
    default:
        return false;
    }

    if (ped->m_pVehicle != vehicle) {
        switch (vehicle->GetCreatedBy()) {
        case RANDOM_VEHICLE:
        case PARKED_VEHICLE:
            break;
        default:
            return false;
        }
    }

    if (CUpsideDownCarCheck{}.IsCarUpsideDown(vehicle)) {
        return false;
    }

    if (!vehicle->CanBeDriven()) {
        return false;
    }

    if (vehicle->IsLawEnforcementVehicle()) {
        return false;
    }

    if (const auto drvr = vehicle->m_pDriver) {
        if (   drvr->IsCreatedByMission()
            || drvr->IsPlayer()
            || ped->GetIntelligence()->IsFriendlyWith(*drvr)
            || CPedGroups::AreInSameGroup(ped, drvr)
        ) {
            return false;
        }
    }

    if (const auto grp = ped->GetGroup()) {
        if (grp->IsAnyoneUsingCar(vehicle)) {
            return false;
        }
    }

    if (vehicle->m_pFire) {
        return false;
    }

    if (vehicle->m_fHealth <= 600.f) {
        return false;
    }

    if (vehicle->IsUpsideDown() || vehicle->IsOnItsSide()) {
        return false;
    }

    if (!IsClearToDriveAway(vehicle)) {
        return false;
    }

    return true;
}

// 0x64F600
void CCarEnterExit::MakeUndraggedDriverPedLeaveCar(const CVehicle* vehicle, const CPed* pedGettingIn) {
    auto& veh = const_cast<CVehicle&>(*vehicle); // TODO: Fix
    auto& ped = const_cast<CPed&>(*pedGettingIn); // TODO: Fix
    veh.m_pDriver->GetEventGroup().Add(CEventDraggedOutCar{ &veh, &ped, true });
}

// 0x64F540
void CCarEnterExit::MakeUndraggedPassengerPedsLeaveCar(const CVehicle* targetVehicle, const CPed* draggedPed, const CPed* ped) {
    for (auto* const passenger : targetVehicle->GetPassengers()) {
        if (!passenger || passenger == draggedPed || passenger->bStayInCarOnJack) {
            continue;
        }
        passenger->GetEventGroup().Add(CEventPedEnteredMyVehicle{ const_cast<CPed*>(ped), const_cast<CVehicle*>(targetVehicle), (eTargetDoor)ComputeTargetDoorToExit(targetVehicle, passenger) });
    }
}

// unused
// 0x650130
void CCarEnterExit::QuitEnteringCar(CPed* ped, CVehicle* vehicle, int32 doorId, bool carWasBeingJacked) {
    RemoveGetInAnims(ped);
    ped->RestartNonPartialAnims();
    if (!RpAnimBlendClumpGetAssociation(ped->GetRpClump(), ANIM_ID_IDLE)) {
        CAnimManager::BlendAnimation(ped->GetRpClump(), ped->m_nAnimGroup, ANIM_ID_IDLE, 1000.0f);
    }

    if (carWasBeingJacked) {
        vehicle->vehicleFlags.bIsBeingCarJacked = true;
    }
    vehicle->m_nNumGettingIn--;

    if (vehicle->IsBike() || vehicle->m_pHandlingData->m_bTandemSeats) {
        switch (doorId) {
        case 8:
        case 10:
            vehicle->SetGettingInFlags(5);
            break;
        case 9:
        case 11:
            vehicle->SetGettingInFlags(10);
            break;
        }
        vehicle->vehicleFlags.bIsBig = false;
    } else {
        switch (doorId) {
        case 8:
            vehicle->SetGettingInFlags(4);
            break;
        case 9:
            vehicle->SetGettingInFlags(8);
            break;
        case 10:
            vehicle->SetGettingInFlags(vehicle->m_nMaxPassengers ? 1 : 3);
            break;
        case 11:
            vehicle->SetGettingInFlags(vehicle->m_nMaxPassengers ? 2 : 3);
            break;
        }
    }
    ped->SetUsesCollision(false);
}

// 0x64F680
void CCarEnterExit::RemoveCarSitAnim(const CPed* ped) {
    for (auto anim = RpAnimBlendClumpGetFirstAssociation(ped->GetRpClump(), ANIMATION_SECONDARY_TASK_ANIM); anim; anim = RpAnimBlendGetNextAssociation(anim, ANIMATION_SECONDARY_TASK_ANIM)) {
        anim->SetFlag(ANIMATION_IS_BLEND_AUTO_REMOVE);
        anim->m_BlendDelta = -1000.f;
    }
    CAnimManager::BlendAnimation(ped->GetRpClump(), ped->m_nAnimGroup, ANIM_ID_IDLE, 1000.0);
}

// 0x64F6E0
void CCarEnterExit::RemoveGetInAnims(const CPed* ped) {
    for (auto anim = RpAnimBlendClumpGetFirstAssociation(ped->GetRpClump(), ANIMATION_IS_PARTIAL); anim; anim = RpAnimBlendGetNextAssociation(anim, ANIMATION_IS_PARTIAL)) {
        anim->SetFlag(ANIMATION_IS_BLEND_AUTO_REMOVE);
        anim->m_BlendDelta = -1000.f;
    }
}

// 0x64F860
void CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle() {
    if (ms_bPedOffsetsCalculated) {
        return;
    }

    const auto animBlockIdxs = {
        CAnimManager::GetAnimationBlockIndex("int_house"),
        CAnimManager::GetAnimationBlockIndex("int_office")
    };

    for (const auto idx : animBlockIdxs) {
        CStreaming::RequestModel(IFPToModelId(idx), STREAMING_KEEP_IN_MEMORY);
    }
    CStreaming::LoadAllRequestedModels(false);

    for (const auto idx : animBlockIdxs) {
        CAnimManager::AddAnimBlockRef(idx);
    }

    {
        const auto anim = CAnimManager::GetAnimAssociation(ANIM_GROUP_DEFAULT, ANIM_ID_GETUP_0);
        CAnimManager::UncompressAnimation(anim->m_BlendHier);
        const auto& seq = anim->m_BlendHier->GetSequences()[0];
        ms_vecPedGetUpAnimOffset = seq.m_FramesNum ? seq.GetUKeyFrame(0)->Trans : CVector{};
    }

    ms_vecPedQuickDraggedOutCarAnimOffset = CVector{ -1.841797f, -0.3261719f, -0.01269531f };

    const std::tuple<AssocGroupId, AnimationId, CVector*> toProcess[]{
        {ANIM_GROUP_INT_HOUSE,  ANIM_ID_BED_IN_L,   &ms_vecPedBedLAnimOffset  },
        {ANIM_GROUP_INT_HOUSE,  ANIM_ID_BED_IN_R,   &ms_vecPedBedRAnimOffset  },
        {ANIM_GROUP_INT_OFFICE, ANIM_ID_OFF_SIT_IN, &ms_vecPedDeskAnimOffset  },
        {ANIM_GROUP_INT_HOUSE,  ANIM_ID_LOU_IN,     &ms_vecPedChairAnimOffset },
    };
    for (const auto [grpId, animId, out] : toProcess) {
        // Calculate translation delta between first and last sequence frames
        *out = [grpId, animId] {
            const auto anim = CAnimManager::GetAnimAssociation(grpId, animId);
            CAnimManager::UncompressAnimation(anim->m_BlendHier);
            const auto& seq = anim->m_BlendHier->GetSequences()[0];
            if (seq.m_FramesNum > 0) {
                return seq.GetUKeyFrame(seq.m_FramesNum - 1)->Trans - seq.GetUKeyFrame(0)->Trans;
            }
            return CVector{};
        }();
    }

    for (const auto idx : animBlockIdxs) {
        CAnimManager::RemoveAnimBlockRef(idx);
    }

    ms_bPedOffsetsCalculated = true;
}

// 0x650280
bool CCarEnterExit::SetPedInCarDirect(CPed* ped, CVehicle* vehicle, int32 doorId, bool bAsDriver) {
    if (bAsDriver) {
        // Warp ped into vehicle
        CTaskSimpleCarSetPedInAsDriver task{ vehicle };
        task.m_bWarpingInToCar = true;
        task.ProcessPed(ped);

        // And make them drive
        ped->GetTaskManager().SetTask(new CTaskComplexCarDriveWander{ vehicle, vehicle->m_autoPilot.m_nCarDrivingStyle, (float)vehicle->m_autoPilot.m_nCruiseSpeed }, TASK_PRIMARY_PRIMARY);

        return true;
    }

    // Warp ped into vehicle
    CTaskSimpleCarSetPedInAsPassenger{ vehicle, (eTargetDoor)doorId, true }.ProcessPed(ped);

    if (vehicle->IsBike()) {
        ped->GetTaskManager().SetTask(new CTaskComplexCarDrive{ vehicle, false }, TASK_PRIMARY_PRIMARY);
    }

    // Set mutal acquaintance respect between the ped and all other occupants up to the ped's seat
    // I assume the function is only ever called with `bAsDriver` if there are no passengers
    // So that's why this code-path is only reachable if `bAsDriver` is false

    const auto SetMutalAcquaintanceWith = [ped](CPed* other) {
        if (other) {
            const auto SetWith = [](CPed* of, CPed* with) {
                if (!of->IsCreatedByMission()) {
                    of->GetAcquaintance().SetAsAcquaintance(ACQUAINTANCE_RESPECT, CPedType::GetPedFlag(with->m_nPedType));
                }
            };
            SetWith(ped, other);
            SetWith(other, ped);
        }
    };

    SetMutalAcquaintanceWith(vehicle->m_pDriver);

    const auto psgrIdx = ComputePassengerIndexFromCarDoor(vehicle, doorId);
    assert(psgrIdx != -1); // I really doubt this can happen, if it does, an `if` has to be added
    rng::for_each(vehicle->GetPassengers() | rng::views::take((size_t)psgrIdx), SetMutalAcquaintanceWith); // Set with all other passengers up to the ped's seat

    return true;
}
