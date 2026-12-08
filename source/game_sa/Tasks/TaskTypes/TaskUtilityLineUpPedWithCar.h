/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#pragma once

#include "Base.h"
#include "Vector.h"
#include "eTargetDoor.h"

class CPed;
class CVehicle;
class CAnimBlendAssociation;

class CTaskUtilityLineUpPedWithCar {
public:
    //! NOTSA: Values of `m_DoorOpenPosType`
    enum eLineUpType : int32 {
        LINE_UP_AT_DOOR         = 0, //!< The ped is put at the door, its height is blended towards the ground
        LINE_UP_AT_DOOR_FALLING = 1, //!< The ped is put at the door, but falls to the ground by gravity
        LINE_UP_FALLING         = 2, //!< The ped stays where it is and falls to the ground by gravity
    };

public:
    CTaskUtilityLineUpPedWithCar(const CVector& offset, int32 time, int32 doorOpenPosType, int32 doorIdx);
    ~CTaskUtilityLineUpPedWithCar() = default; // 0x64FC00

    CVector GetLocalPositionToOpenCarDoor(CVehicle* vehicle, float animProgress, CAnimBlendAssociation* assoc);
    CVector GetPositionToOpenCarDoor(CVehicle* vehicle, float animProgress, CAnimBlendAssociation* assoc);
    bool    ProcessPed(CPed* ped, CVehicle* vehicle, CAnimBlendAssociation* assoc);

    auto GetTargetDoor() const { return (eTargetDoor)m_DoorIdx; }              // NOTSA
    auto GetDoorOpenPosType() const { return (eLineUpType)m_DoorOpenPosType; } // NOTSA
    void SetDoorOpenPosType(eLineUpType type) { m_DoorOpenPosType = type; }    // NOTSA

    static void InjectHooks();

private:
    CVector m_Offset{};          //!< From the door to where the ped was when the line up began (Blended out until `m_EndTime`)
    float   m_DoorOpenPosZ{};    //!< Height the ped stands at when it is at the door
    uint32  m_EndTime{};         //!< When the blend from the ped's initial position and heading is over
    int32   m_DoorOpenPosType{}; //!< See `eLineUpType`
    int32   m_DoorIdx{};         //!< See `eTargetDoor`
};
VALIDATE_SIZE(CTaskUtilityLineUpPedWithCar, 0x1C);
