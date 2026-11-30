/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#include "StdInc.h"

#include "Door.h"

constexpr auto DOOR_SPEED_MIN_LIMIT = 0.001f; // 0x872304
constexpr auto DOOR_SPEED_MIN_LIMIT_TRAIN = 0.002f; // 0x872308
constexpr auto DOOR_DAMP_RATE = 0.97f; // 0x87230C
constexpr auto DOOR_DAMP_RATE_BOAT = 0.98f; // 0x872310
constexpr auto DOOR_DAMP_RATE_FIRETRUCK = 0.92f; // 0x872314
constexpr auto DOOR_DAMP_RATE_BONNET = 0.97f; // 0x872318

constexpr auto DOOR_DAMP_RATE_CHASSIS = 0.98f; // 0x87231C
constexpr auto DOOR_DAMP_RATE_CHASSIS_CUTSCENE = 0.95f; // 0x872320
constexpr auto DOOR_SPRING_RATE_CHASSIS = 0.06f; // 0x872324
constexpr auto DOOR_APPLY_RATE_CHASSIS = 0.025f; // 0x872328
constexpr auto DOOR_APPLY_RATE_CHASSIS_CUTSCENE = 0.0f; // 0x87232C
constexpr auto DOOR_SPEED_MAX_CAPPED_CHASSIS = 0.02f; // 0x872330
constexpr auto DOOR_SPEED_MAX_CAPPED_FIRETRUCK = 0.05f; // 0x872334
constexpr auto DOOR_SPRING_RATE_FIRETRUCK = 0.01f; //0x872338
constexpr auto DOOR_SLAM_SHUT_SPEED = 0.1f; // 0x87233C

void CDoor::InjectHooks() {
    RH_ScopedClass(CDoor);
    RH_ScopedCategoryGlobal();

    RH_ScopedGlobalInstall(Process, 0x6F4040);
    RH_ScopedGlobalInstall(ProcessImpact, 0x6F4540);
    RH_ScopedGlobalInstall(Open, 0x6F4790);
    RH_ScopedGlobalInstall(GetAngleOpenRatio, 0x6F47E0);
    RH_ScopedGlobalInstall(IsClosed, 0x6F4800);
    RH_ScopedGlobalInstall(IsFullyOpen, 0x6F4820);
}

// 0x6F4040
bool CDoor::Process(CVehicle* vehicle, Const CVector& oldMoveSpeed, Const CVector& oldTurnSpeed, Const CVector& offset) {
    auto accel = vehicle->GetSpeed(offset) - (oldTurnSpeed.Cross(offset) + oldMoveSpeed); // vel/oldVel
    accel.z += CTimer::GetTimeStep() * (doorFlags.LowGravity ? 0.0016f : 0.008f);         // TODO: Gravity
    accel     = vehicle->GetMatrix().InverseTransformVector(accel);

    auto dirn = CVector{};
    switch (doorFlags.DirAxis) {
    case DOOR_AXIS_X:     dirn.x = 1.0f; break;
    case DOOR_AXIS_Y:     dirn.y = 1.0f; break;
    case DOOR_AXIS_Z:     dirn.z = 1.0f; break;
    case DOOR_AXIS_NEG_X: dirn.x = -1.0f; break;
    case DOOR_AXIS_NEG_Y: dirn.y = -1.0f; break;
    case DOOR_AXIS_NEG_Z: dirn.z = -1.0f; break;
    default:              NOTSA_UNREACHABLE(); break;
    }

    // 0x6F41B2
    // Rotate the direction around the door's axis by the current angle
    const auto torque = [&]() {
        const auto sinAngle = std::sin(m_Angle);
        if (m_Axis == DOOR_AXIS_Y) {
            // NOTE: OG do not process Y for cars (e.g. gullwing doors if you wish)
            // only case is Marquis and its usage is very specific - for its dangling, folded-up bermuda rig
            assert(vehicle->IsBoat());
            return sinAngle;
        } else {
            const auto cosAngle = std::cos(m_Angle);
            const auto a        = (m_Axis + 1) % 3;
            const auto b        = (m_Axis + 2) % 3;
            const auto newA     = cosAngle * dirn[a] - sinAngle * dirn[b];
            const auto newB     = sinAngle * dirn[a] + cosAngle * dirn[b];
            dirn[a]             = newA;
            dirn[b]             = newB;
            return accel.Cross(dirn)[m_Axis];
        }
    }();

    // Cutscene or airborne chassis parts use reduced rates
    const auto useReducedChassisRates = TheCamera.m_bWideScreenOn || (vehicle->IsAutomobile() && !vehicle->AsAutomobile()->m_nNumContactWheels);

    // 0x6F42A8
    // Angular velocity update
    if (doorFlags.Chassis) {
        // Cutscene or airborne: use reduced apply rate
        const auto applyRate = useReducedChassisRates ? DOOR_APPLY_RATE_CHASSIS_CUTSCENE : DOOR_APPLY_RATE_CHASSIS;
        m_AngVel += applyRate * torque;
    } else if (std::abs(torque) > DOOR_SPEED_MIN_LIMIT || std::abs(m_AngVel) > DOOR_SPEED_MIN_LIMIT) {
        m_AngVel += torque;
    }

    // 0x6F42E8
    // Attenuation (damping + spring)
    if (doorFlags.Chassis) {
        const auto dampRate = useReducedChassisRates ? DOOR_DAMP_RATE_CHASSIS_CUTSCENE : DOOR_DAMP_RATE_CHASSIS;
        m_AngVel            = std::pow(dampRate, CTimer::GetTimeStep()) * m_AngVel - CTimer::GetTimeStep() * m_Angle * DOOR_SPRING_RATE_CHASSIS;
    } else if (vehicle->IsBoat()) {
        m_AngVel *= DOOR_DAMP_RATE_BOAT;
    } else if (ModelIndices::IsFireTruckLadder(vehicle->GetModelIndex())) {
        m_AngVel = DOOR_DAMP_RATE_FIRETRUCK * m_AngVel - CTimer::GetTimeStep() * m_Angle * DOOR_SPRING_RATE_FIRETRUCK;
    } else {
        m_AngVel *= DOOR_DAMP_RATE;
    }

    // Speed limit
    const auto capSpeed = (doorFlags.Chassis) ? DOOR_SPEED_MAX_CAPPED_CHASSIS
                      : (doorFlags.FireTruck) ? DOOR_SPEED_MAX_CAPPED_FIRETRUCK
                                              : CDoor::DOOR_SPEED_MAX_CAPPED;
    m_AngVel = std::clamp(m_AngVel, -capSpeed, capSpeed);
    m_Angle += m_AngVel; // Integration of an angle

    if (!doorFlags.FixedState) {
        m_DoorState = DOOR_NOTHING;
    }

    // Checking corner angles
    const auto isOpenAngleHigher = m_OpenAngle >= m_ClosedAngle;
    const auto hitOpen           = isOpenAngleHigher ? (m_Angle > m_OpenAngle) : (m_Angle < m_OpenAngle);
    const auto hitClosed         = isOpenAngleHigher ? (m_Angle < m_ClosedAngle) : (m_Angle > m_ClosedAngle);

    if (hitOpen) {
        // 0x6F446E
        m_AngVel *= -0.8f; // TODO: define?
        m_Angle = m_OpenAngle;
        if (!doorFlags.FixedState) {
            m_DoorState = DOOR_HIT_MAX_END;
        }
    } else if (hitClosed) {
        // 0x6F4492
        m_Angle = m_ClosedAngle;
        if (doorFlags.Based && !doorFlags.FixedState && std::abs(m_AngVel) > DOOR_SLAM_SHUT_SPEED) {
            m_AngVel    = 0.0f;
            m_DoorState = DOOR_SLAM_SHUT;
            return true;
        }
        m_AngVel *= doorFlags.LowGravity ? -0.9f : -0.4f; // TODO: define?
        if (!doorFlags.FixedState) {
            m_DoorState = DOOR_HIT_MIN_END;
        }
    }
    return false;
}

// 0x6F4540
bool CDoor::ProcessImpact(CVehicle* vehicle, Const CVector& oldMoveSpeed, Const CVector& oldTurnSpeed, Const CVector& offset) {
    constexpr auto POP_OPEN_DOOR_ACCEL_LIMIT = 0.1f; // 0x8D3968

    const auto oldVelocity = oldTurnSpeed.Cross(offset) + oldMoveSpeed;
    const auto accel       = vehicle->GetSpeed(offset) - oldVelocity;

    auto dirn = CVector{};
    switch (doorFlags.DirAxis) {
    case DOOR_AXIS_X:     dirn = vehicle->GetRight();    break;
    case DOOR_AXIS_Y:     dirn = vehicle->GetForward();  break;
    case DOOR_AXIS_Z:     dirn = vehicle->GetUp();       break;
    case DOOR_AXIS_NEG_X: dirn = -vehicle->GetRight();   break;
    case DOOR_AXIS_NEG_Y: dirn = -vehicle->GetForward(); break;
    case DOOR_AXIS_NEG_Z: dirn = -vehicle->GetUp();      break;
    default:              NOTSA_UNREACHABLE();           break;
    }

    // NOTE: OG only computes the cross product for the X and Z axes, for Y axis its oldVelocity.y
    // useless here but lets keep for now
    const auto torque = (m_Axis == DOOR_AXIS_X || m_Axis == DOOR_AXIS_Z)
        ? accel.Cross(dirn)[m_Axis]
        : oldVelocity.y;

    const auto limit = CGeneral::GetRandomNumberInRange(0.75f, 1.5f) * POP_OPEN_DOOR_ACCEL_LIMIT;
    // Is there enough acceleration to pop the door open?
    return m_OpenAngle >= m_ClosedAngle
        ? torque > limit
        : torque < -limit;
}

// 0x6F4790
void CDoor::Open(float angRatio) {
    m_PrevAngle = m_Angle;
    if (angRatio >= 1.0f) {
        m_Angle = m_OpenAngle;
        if (!doorFlags.FixedState) {
            m_DoorState = DOOR_HIT_MAX_END;
        }
    } else {
        m_Angle = angRatio * m_OpenAngle;
        if (m_Angle == 0.0f) {
            m_AngVel = 0.0f;
        }
    }
}

// 0x6F47E0
float CDoor::GetAngleOpenRatio() const {
    if (m_OpenAngle != 0.0f) {
        return m_Angle / m_OpenAngle;
    }
    return 0.0f;
}

// 0x6F4800
bool CDoor::IsClosed() const {
    return m_ClosedAngle == m_Angle;
}

// 0x6F4820
bool CDoor::IsFullyOpen() const {
    return std::abs(GetAngleWhenOpen()) - 0.5f <= std::abs(GetDoorAngle());
}

// NOTSA
CVector CDoor::GetRotation() const {
    CVector rotation{ 0.f, 0.f, 0.f };
    rotation[m_Axis] = m_Angle;
    return rotation;
}

// NOTSA
void CDoor::UpdateFrameMatrix(CMatrix& mat) {
    mat.SetRotateKeepPos(GetRotation());
    mat.UpdateRW();
}
