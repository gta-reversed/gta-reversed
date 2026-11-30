/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#include "StdInc.h"

#include "CustomBuildingDNPipeline.h"
#include "Shadows.h"

void CHeli::InjectHooks() {
    RH_ScopedVirtualClass(CHeli, 0x871680, 71);
    RH_ScopedCategory("Vehicle");

    RH_ScopedInstall(InitHelis, 0x6C4560);
    RH_ScopedInstall(AddHeliSearchLight, 0x6C45B0);
    RH_ScopedInstall(Pre_SearchLightCone, 0x6C4650);
    RH_ScopedInstall(Post_SearchLightCone, 0x6C46E0);
    RH_ScopedInstall(SearchLightCone, 0x6C58E0);
    RH_ScopedInstall(SwitchPoliceHelis, 0x6C4800);
    RH_ScopedInstall(RenderAllHeliSearchLights, 0x6C7C50);
    RH_ScopedInstall(TestSniperCollision, 0x6C6890);
    RH_ScopedVMTInstall(Render, 0x6C4400);
    RH_ScopedVMTInstall(Fix, 0x6C4530);
    RH_ScopedVMTInstall(BurstTyre, 0x6C4330);
    RH_ScopedVMTInstall(SetUpWheelColModel, 0x6C4320);
}

// 0x6C4190
CHeli::CHeli(int32 modelIndex, eVehicleCreatedBy createdBy) : CAutomobile(modelIndex, createdBy, true) {
    m_nVehicleSubType = VEHICLE_TYPE_HELI;

    m_fLeftRightSkid           = 0.0f;
    m_fSteeringUpDown          = 0.0f;
    m_fSteeringLeftRight       = 0.0f;
    m_fAccelerationBreakStatus = 0.0f;

    field_99C = 0;
    m_fRotorZ = 0;
    m_fSecondRotorZ = 0;

    m_fMinAltitude = 10.0f;
    m_fMaxAltitude = 10.0f;

    field_9AC = 10.0f;
    field_9B4 = 0;

    m_nHeliFlags = m_nHeliFlags & 0xFC;
    m_fSearchLightIntensity = 0.0f;
    physicalFlags.bDontCollideWithFlyers = true;

    if (modelIndex == MODEL_HUNTER) {
        m_damageManager.SetDoorStatus(DOOR_LEFT_FRONT, DAMSTATE_OK);
        m_doors[DOOR_LEFT_FRONT].Init((3.0f * PI) / 10.0f, 0.0f, DOOR_AXIS_NEG_X, DOOR_AXIS_Y, DOOR_EXTRA_BASED);
    }

    m_nNumSwatOccupants = 4;
    m_aSwatState.fill(0);

    m_nSearchLightTimer = CTimer::GetTimeInMS();

    m_aSearchLightHistoryX.fill(0.0f);
    m_aSearchLightHistoryY.fill(0.0f);

    m_nShootTimer = 0;
    m_nPoliceShoutTimer = CTimer::GetTimeInMS();

    vehicleFlags.bNeverUseSmallerRemovalRange = true; // 0x6C42BD
    m_autoPilot.m_ucHeliTargetDist2 = 10;

    m_ppGunflashFx = nullptr;
    m_nFiringMultiplier = 16;

    field_9B8 = 0;
    m_bSearchLightEnabled = false;
    field_A14 = CGeneral::GetRandomNumberInRange(2.f, 8.f);
}

// 0x6C4340
CHeli::~CHeli() {
    if (m_ppGunflashFx) {
        for (auto i = 0; i < CVehicle::GetPlaneNumGuns(); i++) {
            if (auto& fx = m_ppGunflashFx[i]) {
                fx->Kill();
                g_fxMan.DestroyFxSystem(fx);
            }
        }
        delete[] m_ppGunflashFx;
        m_ppGunflashFx = nullptr;
    }

    m_vehicleAudio.Terminate();
}

// 0x6C4560
void CHeli::InitHelis() {
    std::ranges::fill(pHelis, nullptr);
    for (auto& light : HeliSearchLights) {
        light.Init();
    }
    NumberOfSearchLights = 0;
    bPoliceHelisAllowed = true;
}

// 0x6C45B0
void CHeli::AddHeliSearchLight(const CVector& origin, const CVector& target, float targetRadius, float power, uint32 coronaIndex, uint8 unknownFlag, uint8 drawShadow) {
    auto& light = HeliSearchLights[NumberOfSearchLights];

    light.m_vecOrigin     = origin;
    light.m_vecTarget     = target;
    light.m_fTargetRadius = targetRadius;
    light.m_fPower        = power;
    light.m_nCoronaIndex  = coronaIndex;
    light.field_24        = unknownFlag;
    light.m_bDrawShadow   = drawShadow;

    NumberOfSearchLights += 1;
}

// 0x6C4640
void CHeli::PreRenderAlways() {
    // NOP
}

// 0x6C4650
void CHeli::Pre_SearchLightCone() {
    ZoneScoped;

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,          RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,             RWRSTATE(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,            RWRSTATE(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,    RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,        RWRSTATE(NULL));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,            RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATESHADEMODE,            RWRSTATE(rwSHADEMODEGOURAUD));
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION,    RWRSTATE(rwALPHATESTFUNCTIONGREATEREQUAL));
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, RWRSTATE(0));
}

// 0x6C46E0
void CHeli::Post_SearchLightCone() {
    ZoneScoped;

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,         RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,          RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,             RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,            RWRSTATE(rwBLENDINVSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,    RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATECULLMODE,             RWRSTATE(rwCULLMODECULLBACK));
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION,    RWRSTATE(rwALPHATESTFUNCTIONGREATER));
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, RWRSTATE(2u));
}

// 0x6C4750
void CHeli::SpecialHeliPreRender() {
    // NOP
}

// 0x6C4760
CVector CHeli::FindSwatPositionRelativeToHeli(int32 swatNumber) {
    CVector result;
    ((void(__thiscall*)(CHeli*, CVector*, int32))0x6C4760)(this, &result, swatNumber);
    return result;

    switch ( swatNumber ) {
    case 0:
        return { -1.2f, -1.0f, -0.5f };
    case 1:
        return { 1.2f,  -1.0f, -0.5f };
    case 2:
        return { -1.2f, 1.0f,  -0.5f };
    case 3:
        return { 1.2f,  1.0f,  -0.5f };
    default:
        return { 0.0f,  0.0f,  0.0f  };
    }
}

// 0x6C4800
void CHeli::SwitchPoliceHelis(bool enable) {
    bPoliceHelisAllowed = enable;
}

// 0x6C58E0
void CHeli::SearchLightCone(
    int32    coronaIndex,
    CVector  origin,
    CVector  target,
    float    targetRadius,
    float    power,
    uint8    clipIfColliding,
    uint8    drawShadow,
    CVector& outTargetPos,
    CVector& outShadowFront,
    CVector& outShadowSide,
    bool     a11,
    float    baseRadius,
    float    a13,
    float    a14,
    float    a15
) {
    // NOTE: `clipIfColliding`, `a11`, `a13`, `a14` and `a15` are unused.
    constexpr auto NUM_CONE_SEGMENTS = 40;

    const CVector dir                = (target - origin).Normalized();
    target += dir * 3.f;

    CColPoint colPoint{};
    CEntity*  hitEntity{};
    if (CWorld::ProcessLineOfSight(origin, target, colPoint, hitEntity, true, false, false, false, false, false, false, false)) {
        target = colPoint.m_vecPoint;
    }
    const CVector farCenter = origin + dir * 100.f;

    const CVector toCam     = (TheCamera.GetPosition() - origin).Normalized();
    const auto    lookingAt = std::pow(std::max(toCam.Dot(dir), 0.f), 6.f);
    CCoronas::RegisterCorona(
        coronaIndex,
        nullptr,
        200,
        200,
        255,
        (uint8)(lookingAt * 255.f),
        origin,
        lookingAt * 20.f,
        100.f,
        CORONATYPE_SHINYSTAR,
        FLARETYPE_NONE,
        CORREFL_SIMPLE,
        LOSCHECK_OFF,
        TRAIL_OFF,
        0.f,
        false,
        1.5f,
        false,
        15.f,
        false,
        false
    );

    std::array<float, NUM_CONE_SEGMENTS + 1> segmentCamDotSq{};
    float                                    maxCamDotSq{};
    CVector                                  shadowFrontPos{}, shadowSidePos{};
    uiTempBufferIndicesStored  = 0;
    uiTempBufferVerticesStored = 0;
    for (auto i = 0; i <= NUM_CONE_SEGMENTS; i++) {
        const CVector right      = dir.Cross({ 0.f, 0.f, 1.f }).Normalized();
        const CVector up         = right.Cross(dir).Normalized();
        const auto    angle      = (float)i * (TWO_PI / NUM_CONE_SEGMENTS);
        const CVector alongRight = right * std::sin(angle);
        const CVector alongUp    = up * std::cos(angle);

        const CVector nearPos    = origin + alongRight * baseRadius + alongUp * baseRadius;
        const CVector farPos     = farCenter + alongRight * targetRadius + alongUp * targetRadius;
        CVector       endPos     = nearPos + (farPos - nearPos) * ((nearPos.z - target.z) / (nearPos.z - farPos.z)); // At the target's height
        if (i == 20) {
            shadowFrontPos = endPos;
        } else if (i == 30) {
            shadowSidePos = endPos;
        }
        if (const CVector nearToEnd = endPos - nearPos; nearToEnd.SquaredMagnitude() > sq(100.f)) {
            endPos = nearPos + nearToEnd.Normalized() * 100.f;
        }

        const auto vtx = uiTempBufferVerticesStored;
        RwIm3DVertexSetPos(&TempBufferVertices.m_3d[vtx + 0], nearPos.x, nearPos.y, nearPos.z);
        RwIm3DVertexSetPos(&TempBufferVertices.m_3d[vtx + 1], endPos.x, endPos.y, endPos.z);

        const auto camDotSq = sq((nearPos - origin).Normalized().Dot(toCam));
        maxCamDotSq         = std::max(maxCamDotSq, camDotSq);
        segmentCamDotSq[i]  = camDotSq;

        if (i != NUM_CONE_SEGMENTS) {
            const auto AddTriangle = [](int32 a, int32 b, int32 c) {
                aTempBufferIndices[uiTempBufferIndicesStored++] = (RxVertexIndex)(a);
                aTempBufferIndices[uiTempBufferIndicesStored++] = (RxVertexIndex)(b);
                aTempBufferIndices[uiTempBufferIndicesStored++] = (RxVertexIndex)(c);
            };
            AddTriangle(vtx, vtx + 3, vtx + 1);
            if (baseRadius > 0.f) {
                AddTriangle(vtx, vtx + 2, vtx + 3);
            }
        }
        uiTempBufferVerticesStored += 2;
    }

    const auto brightness = CCustomBuildingDNPipeline::m_fDNBalanceParam * 0.15f + 0.1f;
    for (auto&& [i, camDotSq] : rngv::enumerate(segmentCamDotSq)) {
        const auto SetColor = [](RwIm3DVertex& vtx, float value) {
            RwIm3DVertexSetRGBA(&vtx, (uint8)(value * 200.f), (uint8)(value * 200.f), (uint8)(value * 255.f), 0);
        };
        SetColor(TempBufferVertices.m_3d[i * 2 + 0], camDotSq * brightness / maxCamDotSq);
        SetColor(TempBufferVertices.m_3d[i * 2 + 1], 0.f);
    }

    if (uiTempBufferIndicesStored > 0 && RwIm3DTransform(TempBufferVertices.m_3d, uiTempBufferVerticesStored, nullptr, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
        RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, aTempBufferIndices, uiTempBufferIndicesStored);
        RwIm3DEnd();
    }

    outTargetPos   = target;
    outShadowFront = shadowFrontPos - target;
    outShadowSide  = shadowSidePos - target;

    if (!drawShadow) {
        return;
    }
    const CVector2D front = CVector2D{ outShadowFront } * 1.2f;
    const CVector2D side  = CVector2D{ outShadowSide } * 1.2f;
    if (front.SquaredMagnitude() >= sq(100.f) || side.SquaredMagnitude() >= sq(100.f)) {
        return;
    }
    const auto camDist = (CVector2D{ target } - TheCamera.GetPosition2D()).Magnitude();
    if (camDist > 25.f) {
        return;
    }
    const auto intensity = (1.f - camDist / 25.f) * power * 0.5f;
    CShadows::StoreShadowToBeRendered(
        SHADOW_ADDITIVE,
        gpShadowExplosionTex,
        target + CVector{ 0.f, 0.f, 5.f },
        front,
        side,
        (int16)(intensity * 128.f),
        (uint8)(intensity * 200.f),
        (uint8)(intensity * 200.f),
        (uint8)(intensity * 255.f),
        15.f,
        true,
        1.f,
        nullptr,
        false
    );
}

// 0x6C6520
CHeli* CHeli::GenerateHeli(CPed* target, bool newsHeli) {
    return ((CHeli * (__cdecl*)(CPed*, bool))0x6C6520)(target, newsHeli);
}

// 0x6C6890
void CHeli::TestSniperCollision(CVector* origin, CVector* target) {
    CVector point = *target - *origin;

    if (point.z >= point.Magnitude() / 2.0f)
        return;

    for (auto& heli : pHelis) {
        if (!heli || heli->physicalFlags.bBulletProof)
            continue;

        const auto mat = (CMatrix*)heli->m_matrix;
        if (CCollision::DistToLine(*origin, *target, mat->TransformPoint({ -0.43f, 1.49f, 1.5f })) < 0.8f) {
            heli->m_fRotationBalance = (float)(CGeneral::GetRandomNumber() < pow(2, 14) - 1) * 0.1f - 0.05f; // 2^14 - 1 = 16383 [-0.05, 0.05]
            heli->BlowUpCar(FindPlayerPed(), false);
            heli->m_nNumSwatOccupants = 0;
        };
    }
}

// 0x6C69C0
bool CHeli::SendDownSwat() {
    return ((bool(__thiscall*)(CHeli*))0x6C69C0)(this);
}

// 0x6C79A0
void CHeli::UpdateHelis() {
    ZoneScoped;

    ((void(__cdecl*)())0x6C79A0)();
}

// 0x6C7C50
void CHeli::RenderAllHeliSearchLights() {
    ZoneScoped;

    for (auto& light : HeliSearchLights | rngv::take(NumberOfSearchLights)) {
        SearchLightCone(
            light.m_nCoronaIndex,
            light.m_vecOrigin,
            light.m_vecTarget,
            light.m_fTargetRadius,
            light.m_fPower,
            light.field_24,
            light.m_bDrawShadow,
            light.m_vecUseless[0],
            light.m_vecUseless[1],
            light.m_vecUseless[2],
            false,
            0.05f,
            0.0f,
            0.0f,
            1.0f
        );
    }
}

// 0x6C6D30
void CHeli::BlowUpCar(CEntity* damager, bool bHideExplosion) {
    plugin::CallMethod<0x6C6D30, CHeli*, CEntity*, uint8>(this, damager, bHideExplosion);
}

// 0x6C4530
void CHeli::Fix() {
    m_damageManager.ResetDamageStatus();
    SetupDamageAfterLoad();
}

// 0x6C4330
bool CHeli::BurstTyre(uint8 tyreComponentId, bool bPhysicalEffect) {
    return false;
}

// 0x6C4320
bool CHeli::SetUpWheelColModel(CColModel* wheelCol) {
    return false;
}

// 0x6C4830
void CHeli::ProcessControlInputs(uint8 playerNum) {
    plugin::CallMethod<0x6C4830, CHeli*, uint8>(this, playerNum);
}

// 0x6C4400
void CHeli::Render() {
    auto* mi = GetVehicleModelInfo();
    m_nTimeTillWeNeedThisCar = CTimer::GetTimeInMS() + 3000;
    mi->SetVehicleColour(m_nPrimaryColor, m_nSecondaryColor, m_nTertiaryColor, m_nQuaternaryColor);

    auto staticRotor = m_aCarNodes[HELI_STATIC_ROTOR];
    RpAtomic* data = nullptr;
    if (staticRotor) {
        RwFrameForAllObjects(staticRotor, GetCurrentAtomicObjectCB, &data);
        if (data)
            CVehicle::SetComponentAtomicAlpha(data, 255);
    }

    auto staticRotor2 = m_aCarNodes[HELI_STATIC_ROTOR2];
    data = nullptr;
    if (staticRotor2) {
        RwFrameForAllObjects(staticRotor2, GetCurrentAtomicObjectCB, &data);
        if (data)
            CVehicle::SetComponentAtomicAlpha(data, 255);
    }

    auto movingRotor = m_aCarNodes[HELI_MOVING_ROTOR];
    data = nullptr;
    if (movingRotor) {
        RwFrameForAllObjects(movingRotor, GetCurrentAtomicObjectCB, &data);
        if (data)
            CVehicle::SetComponentAtomicAlpha(data, 0);
    }

    auto movingRotor2 = m_aCarNodes[HELI_MOVING_ROTOR2];
    data = nullptr;
    if (movingRotor2) {
        RwFrameForAllObjects(movingRotor2, GetCurrentAtomicObjectCB, &data);
        if (data)
            CVehicle::SetComponentAtomicAlpha(data, 0);
    }

    CEntity::Render(); // exactly CEntity
}

// 0x6C4550
void CHeli::SetupDamageAfterLoad() {
    vehicleFlags.bIsDamaged = false;
}

// 0x6C4E60
void CHeli::ProcessFlyingCarStuff() {
    plugin::CallMethod<0x6C4E60, CHeli*>(this);
}

// 0x6C5420
void CHeli::PreRender() {
    plugin::CallMethod<0x6C5420, CHeli*>(this);
}

// 0x6C7050
void CHeli::ProcessControl() {
    plugin::CallMethod<0x6C7050, CHeli*>(this);
}
