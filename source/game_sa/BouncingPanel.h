#pragma once

#include "Vector.h"

class CVehicle;
struct RwFrame;

class CBouncingPanel {
    static inline auto& BOUNCE_SPRING_DAMP_MULT    = StaticRef<float>(0x8D3954); // 0.95f
    static inline auto& BOUNCE_SPRING_RETURN_MULT  = StaticRef<float>(0x8D3958); // 0.1f
    static inline auto& BOUNCE_VEL_CHANGE_LIMIT    = StaticRef<float>(0x8D395C); // 0.1f
    static inline auto& BOUNCE_HANGING_DAMP_MULT   = StaticRef<float>(0x8D3960); // 0.98f
    static inline auto& BOUNCE_HANGING_RETURN_MULT = StaticRef<float>(0x8D3964); // 0.02f

public:
    uint16  m_ComponentIndex{ UINT16_MAX };
    uint16  m_BounceAxis{};
    float   m_BounceApplyMult{};
    CVector m_BounceAngle{};
    CVector m_BounceTurnSpeed{};

public:
    CBouncingPanel() = default;

    static void InjectHooks();

    void ResetPanel();
    void SetPanel(int16 compId, int16 axis, float mult);
    void ProcessPanel(CVehicle* vehicle, RwFrame* frame, CVector oldMoveSpeed, CVector oldTurnSpeed, float returnMult, float dampMult);
};
VALIDATE_SIZE(CBouncingPanel, 0x20);
