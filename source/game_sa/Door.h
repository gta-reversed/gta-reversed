/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#pragma once

#include "Vector.h"

class CVehicle;

enum eDoorAxis : uint8 {
    DOOR_AXIS_X     = 0, // +X axis
    DOOR_AXIS_Y     = 1, // +Y axis
    DOOR_AXIS_Z     = 2, // +Z axis

    DOOR_AXIS_NEG_X = 3, // -X axis
    DOOR_AXIS_NEG_Y = 4, // -Y axis
    DOOR_AXIS_NEG_Z = 5, // -Z axis
};

enum eDoorExtraFlags : uint16 {
    DOOR_EXTRA_NONE        = 0x0,   // No door?

    // eDoorAxis

    DOOR_EXTRA_DIRN_MASK   = 0x0F,  // Masks out direction from m_nDirn (eDoorAxis)

    DOOR_EXTRA_BASED       = 0x10,  // Standard door locking behavior
    DOOR_EXTRA_LOW_GRAVITY = 0x20,  // Reduced gravity on door (used for bonnet)
    DOOR_EXTRA_CHASSIS     = 0x40,  // Chassis suspension door (swinging chassis)
    DOOR_EXTRA_FIXEDSTATE  = 0x80,  // Fixed state door (chassis doors)
    DOOR_EXTRA_FIRETRUCK   = 0x100, // Limit angular speed
};

enum eDoorState : uint8 {
    DOOR_NOTHING,
    DOOR_HIT_MAX_END,
    DOOR_HIT_MIN_END,
    DOOR_POP_OPEN,
    DOOR_SLAM_SHUT
};

class CDoor {
public:
    float m_OpenAngle{};
    float m_ClosedAngle{};

    union {
        uint16 m_Dirn{};
        struct {
            uint16 Direction : 4;
            uint16 bBased : 1;
            uint16 bLowGravity : 1;
            uint16 bChassis : 1;
            uint16 bFixedState : 1;
            uint16 bFireTruck : 1;
        } doorFlags;
    };
    eDoorAxis  m_Axis{}; // X, Y, Z - Right/left, front/back, up/down
    eDoorState m_DoorState{};

    float m_Angle{};
    float m_PrevAngle{};
    float m_AngVel{};    // Angular velocity

    inline static float DOOR_SPEED_MAX_CAPPED = 0.5f; // 0x8D3950

public:
    CDoor() = default;

    void Init(float open, float closed, eDoorAxis dirn, eDoorAxis axis, uint16 /*eDoorExtraFlags*/ extraFlags) {
        m_OpenAngle = open;  
        m_ClosedAngle = closed;
        m_Axis = axis;  

        m_Dirn = dirn | extraFlags;
    }

    bool Process(CVehicle* vehicle, Const CVector& oldMoveSpeed, Const CVector& oldTurnSpeed, Const CVector& offset);
    bool ProcessImpact(CVehicle* vehicle, Const CVector& oldMoveSpeed, Const CVector& oldTurnSpeed, Const CVector& offset);
    void Open(float angRatio);

    // There was a typo in the names of some functions
    // it has been corrected: `Ret` has been changed to `Get`

    float GetDoorAngVel() const { return m_AngVel; } // RetDoorAngVel
    float GetDoorAngle() const { return m_Angle; } // RetDoorAngle
    float GetAngleWhenClosed() const { return m_ClosedAngle; } // RetAngleWhenClosed
    float GetAngleWhenOpen() const { return m_OpenAngle; } // RetAngleWhenOpen
    float GetAngleOpenRatio() const;
    bool IsClosed() const;
    bool IsFullyOpen() const;

    eDoorAxis GetAxes() const { return m_Axis; } // RetAxes
    eDoorState GetDoorState() const { return m_DoorState; } // RetDoorState

    void SetExtraWheelPositions(float wheel1, float wheel2, float wheel3, float wheel4) {
        m_OpenAngle = wheel1;
        m_ClosedAngle = wheel2;
        m_Angle = wheel3;
        m_PrevAngle = wheel4;
    }

    void GetExtraWheelPositions(float& wheel1, float& wheel2, float& wheel3, float& wheel4) {
        wheel1 = m_OpenAngle;
        wheel2 = m_ClosedAngle;
        wheel3 = m_Angle;
        wheel4 = m_PrevAngle;
    }

    // NOTSA
    void UpdateFrameMatrix(CMatrix& mat);
    void OpenFully() { m_Angle = m_OpenAngle; }
    void CloseFully() { m_Angle = m_ClosedAngle; }

private:
    friend void InjectHooksMain();
    static void InjectHooks();

    CVector GetRotation() const;
};

VALIDATE_SIZE(CDoor, 0x18);
