#include "StdInc.h"
#include "BouncingPanel.h"

void CBouncingPanel::InjectHooks() {
    RH_ScopedClass(CBouncingPanel);
    RH_ScopedCategoryGlobal();

    RH_ScopedInstall(ResetPanel, 0x6F4910);
    RH_ScopedInstall(SetPanel, 0x6F4920);
    RH_ScopedInstall(ProcessPanel, 0x6F49A0);
}

// 0x6F4910
void CBouncingPanel::ResetPanel() {
    m_ComponentIndex = UINT16_MAX;
}

// 0x6F4920
void CBouncingPanel::SetPanel(int16 compId, int16 axis, float mult) {
    m_ComponentIndex  = compId;
    m_BounceAxis      = axis;
    m_BounceApplyMult = mult;
    m_BounceAngle     = CVector();
    m_BounceTurnSpeed = CVector();
}

// 0x6F49A0
void CBouncingPanel::ProcessPanel(CVehicle* vehicle, RwFrame* frame, CVector oldMoveSpeed, CVector oldTurnSpeed, float returnMult, float dampMult) {
    CMatrix     frameMat{ RwFrameGetMatrix(frame) };
    const auto& vehMat     = vehicle->GetMatrix();
    const auto  compPos    = vehMat.TransformVector(frameMat.GetPosition());
    const auto  localAccel = vehMat.InverseTransformVector(vehicle->GetSpeed(compPos) - (oldTurnSpeed.Cross(compPos) + oldMoveSpeed));

    // scaled and clamped contribution of an acceleration component to the bounce velocity
    const auto GetAngleChange = [this](float accel) {
        return std::clamp(accel, -BOUNCE_VEL_CHANGE_LIMIT, BOUNCE_VEL_CHANGE_LIMIT) * m_BounceApplyMult;
    };

    switch (m_BounceAxis) {
    case 0: { // X
        m_BounceTurnSpeed.y += GetAngleChange(localAccel.z);
        m_BounceTurnSpeed.z += GetAngleChange(localAccel.y);
        break;
    }
    case 1: { // Y
        m_BounceTurnSpeed.x += GetAngleChange(localAccel.z);
        m_BounceTurnSpeed.z += GetAngleChange(localAccel.y);
        break;
    }
    case 2: { // Z
        m_BounceTurnSpeed.x += GetAngleChange(localAccel.y);
        m_BounceTurnSpeed.y += GetAngleChange(localAccel.x);
        break;
    }
    }

    const auto areMultsSet = returnMult > -1.0f && dampMult > -1.0f;
    {
        const auto rtnMult = areMultsSet ? returnMult
                                         : ((m_BounceAxis == 2) ? BOUNCE_HANGING_RETURN_MULT : BOUNCE_SPRING_RETURN_MULT);

        m_BounceTurnSpeed -= rtnMult * m_BounceAngle * CTimer::GetTimeStep();
    }
    {
        const auto dmpMult = areMultsSet ? dampMult
                                         : ((m_BounceAxis == 2) ? BOUNCE_HANGING_DAMP_MULT : BOUNCE_SPRING_DAMP_MULT);

        m_BounceTurnSpeed *= std::pow(dmpMult, CTimer::GetTimeStep());
    }
    m_BounceAngle += m_BounceTurnSpeed * CTimer::GetTimeStep();

    // write the rotation back into the frame matrix
    switch (m_BounceAxis) {
    case 0: {
        auto& right = frameMat.GetRight();
        right.y     = m_BounceAngle.z;
        right.z     = m_BounceAngle.y;
        break;
    }
    case 1: {
        auto& fwd = frameMat.GetForward();
        fwd.x     = m_BounceAngle.z;
        fwd.z     = m_BounceAngle.x;
        break;
    }
    case 2: {
        auto& up = frameMat.GetUp();
        up.y     = m_BounceAngle.x;
        up.x     = m_BounceAngle.y;
        break;
    }
    }

    frameMat.UpdateRW();
}
