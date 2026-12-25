#include "StdInc.h"
#include "General.h"
#include "Automobile.h"
#include "Bike.h"
#include "Plane.h"
#include "TaskComplexProstituteSolicit.h"
#include "Draw.h"
#include "GameLogic.h"
#include "TaskSimpleUseGun.h"
#include "TaskSimpleSwim.h"
#include "TaskSimpleClimb.h"
#include "Ragdoll/IKChainManager.h"

#include "Cam.h"
#include "TimeCycle.h"
#include "Camera.h"
#include "Shadows.h"
#include "IdleCam.h"
#include "InterestingEvents.h"
#include "ModelIndices.h"
#include "HandShaker.h"

auto& gbFirstPersonRunThisFrame = StaticRef<bool>(0xB6EC20);
auto& gLastFrameProcessedDWCineyCam = StaticRef<uint32>(0x8CCB9C);
static auto& s_DWCineyCamSceneEndTime = StaticRef<uint32>(0x8CCBA4);

static auto& s_ExitCam = StaticRef<std::array<bool, MODE_SYPHON_CRIM_IN_FRONT + 1>>(0xB6EC5C);

static inline auto& DWCineyCamLastPos = StaticRef<CVector>(0xB6FE8C);
static inline auto& DWCineyCamLastUp = StaticRef<CVector>(0xB6FE98);
static inline auto& DWCineyCamLastRight = StaticRef<CVector>(0xB6FEA4);
static inline auto& DWCineyCamLastFwd = StaticRef<CVector>(0xB6FEB0);

static inline auto& DWCineyCamLastNearClip = StaticRef<float>(0xB6EC08);
static inline auto& DWCineyCamLastFov = StaticRef<float>(0xB6EC0C);

// 0x509AE0
static void WellBufferMe(float target, float& valueToChange, float& speedSoFar, float topSpeed, float speedStep, bool isAnAngle) {
    const auto valueToTargetDiff = [&] {
        auto d = target - valueToChange;
        if (isAnAngle) {
            for (; d >= DegreesToRadians(180.0f); d -= DegreesToRadians(360.0f)) {
                ;
            }
            for (; d < DegreesToRadians(-180.0f); d += DegreesToRadians(360.0f)) {
                ;
            }
        }
        return d;
    }();

    const auto fullSpeedStep = valueToTargetDiff * topSpeed;
    speedSoFar += std::abs(std::abs(fullSpeedStep - speedSoFar) * CTimer::GetTimeStep() * speedStep);

    if (fullSpeedStep >= 0.0f || fullSpeedStep <= speedSoFar) {
        if (fullSpeedStep > 0.0f && fullSpeedStep < speedSoFar) {
            speedSoFar = fullSpeedStep;
        }
    } else {
        speedSoFar = fullSpeedStep;
    }

    valueToChange += std::min(CTimer::GetTimeStep(), 10.0f) * speedSoFar;
}

// 0x509BE0
static void WrapAngle(float& angle) {
    while (angle >= DegreesToRadians(180.0f)) {
        angle -= DegreesToRadians(360.0f);
    }
    while (angle < DegreesToRadians(-180.0f)) {
        angle += DegreesToRadians(360.0f);
    }
}

void CCam::InjectHooks() {
    RH_ScopedClass(CCam);
    RH_ScopedCategory("Camera");

    RH_ScopedInstall(Constructor, 0x517730);
    RH_ScopedInstall(Init, 0x50E490);
    RH_ScopedInstall(CacheLastSettingsDWCineyCam, 0x50D7A0);
    RH_ScopedInstall(DoCamBump, 0x50CB30);
    RH_ScopedInstall(Finalise_DW_CineyCams, 0x50DD70);
    RH_ScopedInstall(GetCoreDataForDWCineyCamMode, 0x517130);
    RH_ScopedInstall(GetLookFromLampPostPos, 0x5161A0);
    RH_ScopedInstall(GetVectorsReadyForRW, 0x509CE0);
    RH_ScopedInstall(Get_TwoPlayer_AimVector, 0x513E40);
    RH_ScopedInstall(IsTimeToExitThisDWCineyCamMode, 0x517400);
    RH_ScopedInstall(KeepTrackOfTheSpeed, 0x509DF0);
    RH_ScopedInstall(LookBehind, 0x520690, { .Reversed = false });
    RH_ScopedInstall(LookRight, 0x520E40, { .Reversed = false });
    RH_ScopedInstall(RotCamIfInFrontCar, 0x50A4F0);
    RH_ScopedInstall(Using3rdPersonMouseCam, 0x50A850);
    RH_ScopedInstall(Process, 0x526FC0, { .Reversed = false });
    RH_ScopedInstall(ProcessArrestCamOne, 0x518500, { .Reversed = false });
    RH_ScopedInstall(ProcessPedsDeadBaby, 0x519250, { .Reversed = false });
    RH_ScopedInstall(Process_1rstPersonPedOnPC, 0x50EB70, { .Reversed = false });
    RH_ScopedInstall(Process_1stPerson, 0x517EA0);
    RH_ScopedInstall(Process_AimWeapon, 0x521500, { .Reversed = false });
    RH_ScopedInstall(Process_AttachedCam, 0x512B10, { .Reversed = false });
    RH_ScopedInstall(Process_Cam_TwoPlayer, 0x525E50, { .Reversed = false });
    RH_ScopedInstall(Process_Cam_TwoPlayer_InCarAndShooting, 0x519810, { .Reversed = false });
    RH_ScopedInstall(Process_Cam_TwoPlayer_Separate_Cars, 0x513510, { .Reversed = false });
    RH_ScopedInstall(Process_Cam_TwoPlayer_Separate_Cars_TopDown, 0x513BE0);
    RH_ScopedInstall(Process_DW_BirdyCam, 0x51B850, { .Reversed = false });
    RH_ScopedInstall(Process_DW_CamManCam, 0x51B120, { .Reversed = false });
    RH_ScopedInstall(Process_DW_HeliChaseCam, 0x51A740, { .Reversed = false });
    RH_ScopedInstall(Process_DW_PlaneCam1, 0x51C760, { .Reversed = false });
    RH_ScopedInstall(Process_DW_PlaneCam2, 0x51CC30, { .Reversed = false });
    RH_ScopedInstall(Process_DW_PlaneCam3, 0x51D100, { .Reversed = false });
    RH_ScopedInstall(Process_DW_PlaneSpotterCam, 0x51C250, { .Reversed = false });
    RH_ScopedInstall(Process_Editor, 0x50F3F0);
    RH_ScopedInstall(Process_Fixed, 0x51D470);
    RH_ScopedInstall(Process_FlyBy, 0x5B25F0, { .Reversed = false });
    RH_ScopedInstall(Process_FollowCar_SA, 0x5245B0);
    RH_ScopedInstall(Process_FollowPedWithMouse, 0x50F970, { .Reversed = false });
    RH_ScopedInstall(Process_FollowPed_SA, 0x522D40);
    RH_ScopedInstall(Process_M16_1stPerson, 0x5105C0, { .Reversed = false });
    RH_ScopedInstall(Process_Rocket, 0x511B50);
    RH_ScopedInstall(Process_SpecialFixedForSyphon, 0x517500, { .Reversed = false });
    RH_ScopedInstall(Process_WheelCam, 0x512110, { .Reversed = false });

    RH_ScopedGlobalInstall(WellBufferMe, 0x509AE0);
    RH_ScopedGlobalInstall(WrapAngle, 0x509BE0);
}

// 0x517730
CCam::CCam() {
    Init();
}

// 0x50E490
void CCam::Init() {
    m_vecFront = CVector(0, 0, -1);
    m_vecUp = CVector(0, 0, 1);
    m_nMode = eCamMode::MODE_FOLLOWPED;
    m_bRotating = false;
    m_nDoCollisionChecksOnFrameNum = 1;
    m_nDoCollisionCheckEveryNumOfFrames = 9;
    m_nFrameNumWereAt = 0;
    m_bCollisionChecksOn = true;
    m_fRealGroundDist = 0.0f;
    m_fBetaSpeed = 0.0f;
    m_fAlphaSpeed = 0.0f;
    m_fCameraHeightMultiplier = 0.75;
    m_fMaxRoleAngle = DegreesToRadians(20.0f);
    m_fDistance = 30.0f;
    m_fDistanceSpeed = 0.0f;
    m_pLastCarEntered = nullptr;
    m_pLastPedLookedAt = nullptr;
    m_bResetStatics = true;
    m_fHorizontalAngle = 0.0f;
    m_fTilt = 0.0f;
    m_fTiltSpeed = 0.0f;
    m_bFixingBeta = false;
    m_fCaMinDistance = 0.0f;
    m_fCaMaxDistance = 0.0f;
    m_bLookingBehind = false;
    m_bLookingLeft = false;
    m_bLookingRight = false;
    m_fPlayerInFrontSyphonAngleOffSet = DegreesToRadians(20.0f);
    m_fSyphonModeTargetZOffSet = 0.5f;
    m_fRadiusForDead = 1.5f;
    m_nDirectionWasLooking = 3; // TODO: enum
    m_bLookBehindCamWasInFront = 0;
    m_fRoll = 0.0f;
    m_fRollSpeed = 0.0f;
    m_fCloseInPedHeightOffset = 0.0f;
    m_fCloseInPedHeightOffsetSpeed = 0.0f;
    m_fCloseInCarHeightOffset = 0.0f;
    m_fCloseInCarHeightOffsetSpeed = 0.0f;
    m_fPedBetweenCameraHeightOffset = 0.0f;
    m_fTargetBeta = 0.0f;
    m_fBufferedTargetBeta = 0.0f;
    m_fBufferedTargetOrientation = 0.0f;
    m_fBufferedTargetOrientationSpeed = 0.0f;
    m_fDimensionOfHighestNearCar = 0.0;
    m_fBeta_Targeting = 0.0f;
    m_fX_Targetting = 0.0f;
    m_fY_Targetting = 0.0f;
    m_pCarWeAreFocussingOn = nullptr;
    m_pCarWeAreFocussingOnI = nullptr;
    m_fCamBumpedHorz = 1.0f;
    m_fCamBumpedVert = 0.0f;
    m_nCamBumpedTime = 0;
    for (int i = 0; i < 4; ++i) {
        m_anTargetHistoryTime[i] = 0;
        m_avecTargetHistoryPos[i] = CVector{};
    }
    m_nCurrentHistoryPoints = 0;
    gPlayerPedVisible = true;
    gbCineyCamMessageDisplayed = 2; // TODO: enum
    gCameraDirection = 3; // TODO: enum
    gCameraMode = (eCamMode)-1;
    gLastTime2PlayerCameraWasOK = 0;
    gLastTime2PlayerCameraCollided = 0;
    TheCamera.m_bCinemaCamera = false;
}

// 0x50D7A0
void CCam::CacheLastSettingsDWCineyCam() {
    DWCineyCamLastUp       = m_vecUp;
    DWCineyCamLastFwd      = m_vecFront;
    DWCineyCamLastRight    = CrossProduct(m_vecFront, m_vecUp);
    DWCineyCamLastFov      = m_fFOV;
    DWCineyCamLastNearClip = RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    DWCineyCamLastPos      = m_vecSource;
}

// 0x50CB30
void CCam::DoCamBump(float horizontal, float vertical) {
    m_fCamBumpedHorz = horizontal;
    m_fCamBumpedVert = vertical;
    m_nCamBumpedTime = CTimer::GetTimeInMS();
}

// 0x50DD70
void CCam::Finalise_DW_CineyCams(const CVector& src, const CVector& dest, float roll, float fov, float nearClip, float shakeDegree) {
    m_vecFront  = (dest - src).Normalized();
    m_vecSource = src;

    // What is this thing?
    {
        auto rightDir = m_vecFront.Cross({ std::sin(roll), 0.0f, std::cos(roll) }).Normalized();
        m_vecUp       = rightDir.Cross(m_vecFront);
        if (m_vecFront.x == 0.0f && m_vecFront.y == 0.0f) {
            m_vecFront.x = m_vecFront.y = 0.0001f;
        }
        rightDir = CrossProduct(m_vecFront, m_vecUp).Normalized();
        m_vecUp  = CrossProduct(rightDir, m_vecFront);
    }

    m_fFOV = fov;
    RwCameraSetNearClipPlane(Scene.m_pRwCamera, 0.4f); // meant to use nearClip here?
    CacheLastSettingsDWCineyCam();
    gLastFrameProcessedDWCineyCam = CTimer::GetFrameCounter();

    gHandShaker[0].Process(shakeDegree);
    m_vecFront = gHandShaker[0].m_resultMat.TransformVector(m_vecFront).Normalized();

    {
        auto rightDir = m_vecFront.Cross({ std::sin(roll), 0.0f, std::cos(roll) }).Normalized();
        m_vecUp       = rightDir.Cross(m_vecFront);
        if (m_vecFront.x == 0.0f && m_vecFront.y == 0.0f) {
            m_vecFront.x = m_vecFront.y = 0.0001f;
        }
        rightDir = m_vecFront.Cross(m_vecUp).Normalized();
        m_vecUp  = rightDir.Cross(m_vecFront);
    }
}

// 0x517130
void CCam::GetCoreDataForDWCineyCamMode(
    CEntity*& entity,
    CVehicle*& vehicle,
    CVector& dest,
    CVector& src,
    CVector& targetUp,
    CVector& targetRight,
    CVector& targetFwd,
    CVector& targetVel,
    float& targetSpeed,
    CVector& targetAngVel,
    float& targetAngSpeed,
    CColSphere& colSphere
) {
    entity         = m_pCamTargetEntity;
    vehicle        = entity->AsVehicle();
    dest           = entity->GetPosition();
    src            = DWCineyCamLastPos;
    targetUp       = entity->GetUpVector();
    targetRight    = entity->GetRightVector();
    targetFwd      = entity->GetForwardVector();
    targetVel      = entity->AsPhysical()->GetMoveSpeed();
    targetSpeed    = targetVel.Magnitude();
    targetAngVel   = entity->AsPhysical()->GetTurnSpeed();
    targetAngSpeed = targetAngVel.Magnitude();

    colSphere.Set(
        entity->GetModelInfo()->GetColModel()->GetBoundRadius(),
        entity->GetBoundCentre(),
        eSurfaceType::SURFACE_DEFAULT
    );
}

// 0x5161A0
bool CCam::GetLookFromLampPostPos(CEntity* target, CPed* cop, const CVector& targetPos, CVector& outPos) {
    static auto& s_BestDistance = StaticRef<float>(0x8CC8D8);

    int16                    count{};
    std::array<CEntity*, 16> entities;
    CWorld::FindObjectsInRange(targetPos, 30.0f, true, &count, 0xF, entities.data(), false, false, false, true, true);

    CEntity* winner{};
    auto     closestDistDiff = 10000.0f;
    for (auto* const entity : entities | rngv::take(count)) {
        if (!entity->m_bIsStatic && !entity->m_bIsStaticWaitingForCollision) {
            continue;
        }
        if (entity->GetMatrix().GetUp().z <= 0.9f) {
            continue;
        }
        if (!IsLampPost((eModelID)entity->GetModelIndex())) {
            continue;
        }

        const auto dist = CVector2D::Dist(entity->GetPosition(), targetPos);
        if (dist <= 5.0f || std::abs(s_BestDistance - dist) >= closestDistDiff) {
            continue;
        }

        const auto topPos = entity->GetMatrix().TransformPoint(entity->GetColModel()->GetBoundingBox().m_vecMax);
        const auto dir    = (topPos - targetPos).Normalized();
        if (!CWorld::GetIsLineOfSightClear(topPos, dir + targetPos, true, false, false, false, false, true, true)) {
            continue;
        }

        winner          = entity;
        outPos          = topPos;
        closestDistDiff = std::abs(s_BestDistance - dist);
    }
    return winner != nullptr;
}

// 0x509CE0
void CCam::GetVectorsReadyForRW() {
    m_vecFront = m_vecFront.Normalized();
    if (m_vecFront.x == 0.0f && m_vecFront.y == 0.0f) {
        m_vecFront.x = m_vecFront.y = 0.0001f;
    }
    const auto a = CrossProduct(m_vecFront, { 0.0f, 0.0f, 1.0f }).Normalized();
    m_vecUp = CrossProduct(a, m_vecFront);
}

// 0x513E40 -- not tested
void CCam::Get_TwoPlayer_AimVector(CVector& out) {
    const auto player = [&] {
        auto* p1 = FindPlayerPed(PED_TYPE_PLAYER1);
        if (p1->m_pVehicle && !p1->m_pVehicle->IsDriver(p1)) {
            return FindPlayerPed(PED_TYPE_PLAYER2);
        }
        return p1;
    }();

    const auto weaponInfo = player->GetActiveWeapon().GetWeaponInfo(player);
    const auto nearestTargetEntityInScreen = CWeapon::FindNearestTargetEntityWithScreenCoors(
        m_fX_Targetting,
        m_fY_Targetting,
        2 * weaponInfo.m_fWeaponRange,
        player->GetPosition()
    );

    if (nearestTargetEntityInScreen) {
        out = nearestTargetEntityInScreen->GetPosition() - m_vecSource;
    } else {
        const auto right  = CrossProduct(m_vecFront, m_vecUp);
        const auto tanFov = std::tan(m_fFOV * PI / 360.0f);

        out = m_fX_Targetting * m_fY_Targetting * tanFov * right + m_vecFront - tanFov / CDraw::ms_fAspectRatio * m_vecUp;
    }
    out = out.Normalized();
}

// 0x517400
bool CCam::IsTimeToExitThisDWCineyCamMode(int32 camId, const CVector& src, const CVector& dst, float t, bool lineOfSightCheck) {
    if (s_ExitCam[camId]) {
        return true;
    }

    if (camId < MODE_FOLLOW_PED_WITH_BIND || camId > MODE_SYPHON_CRIM_IN_FRONT) {
        return false;
    }

    // One for each mode from `MODE_FOLLOW_PED_WITH_BIND` to `MODE_SYPHON_CRIM_IN_FRONT`
    static constexpr std::array<float, 9> s_MinDistances{ 3.0f, 3.0f, 1.0f, 3.0f, 5.0f, 3.0f, 3.0f, 3.0f, 3.0f };                 // 0x8CCBCC
    static constexpr std::array<float, 9> s_MaxDistances{ 185.0f, 100.0f, 100.0f, 100.0f, 30.0f, 30.0f, 100.0f, 100.0f, 100.0f }; // 0x8CCBF0

    const auto dist         = (dst - src).Magnitude();
    const auto isWithinBand = dist >= s_MinDistances[camId - MODE_FOLLOW_PED_WITH_BIND]
                           && dist <= s_MaxDistances[camId - MODE_FOLLOW_PED_WITH_BIND];

    bool isLosClear = true;
    if (lineOfSightCheck) {
        CWorld::pIgnoreEntity = m_pCamTargetEntity;
        CColPoint colPoint{};
        CEntity*  hitEntity{};
        isLosClear = !CWorld::ProcessLineOfSight(dst, src, colPoint, hitEntity, true, true, false, false, false, false, false, false);
        CWorld::pIgnoreEntity = nullptr;
    }

    return !isWithinBand || !isLosClear || CTimer::GetTimeInMS() > s_DWCineyCamSceneEndTime;
}

// 0x509DF0
void CCam::KeepTrackOfTheSpeed(const CVector& source, const CVector& target, const CVector& up, const float& alpha, const float& beta, const float& fov) {
    static auto& s_PreviousSource = StaticRef<CVector>(0xB6FF80); // = source;
    static auto& s_PreviousTarget = StaticRef<CVector>(0xB6FF74); // = target;
    static auto& s_PreviousUp     = StaticRef<CVector>(0xB6FF68); // = up;
    static auto& s_PreviousBeta   = StaticRef<float>(0xB6FF64);   // = beta;
    static auto& s_PreviousAlpha  = StaticRef<float>(0xB6FF60);   // = alpha;
    static auto& s_PreviousFov    = StaticRef<float>(0xB6FF5C);   // = fov;

    if (TheCamera.m_bJust_Switched) {
        s_PreviousSource = source;
        s_PreviousTarget = target;
        s_PreviousUp     = up;
    }

    m_vecSourceSpeedOverOneFrame = source - s_PreviousSource;
    m_vecTargetSpeedOverOneFrame = target - s_PreviousTarget;
    m_vecUpOverOneFrame          = up - s_PreviousUp;

    m_fFovSpeedOverOneFrame  = fov - s_PreviousFov;
    m_fBetaSpeedOverOneFrame = beta - s_PreviousBeta;
    WrapAngle(m_fBetaSpeedOverOneFrame);
    m_fAlphaSpeedOverOneFrame = alpha - s_PreviousAlpha;
    WrapAngle(m_fAlphaSpeedOverOneFrame);

    s_PreviousSource = source;
    s_PreviousTarget = target;
    s_PreviousUp     = up;
    s_PreviousBeta   = beta;
    s_PreviousAlpha  = alpha;
    s_PreviousFov    = fov;
}

// 0x520690
void CCam::LookBehind() {
    NOTSA_UNREACHABLE();
}

// 0x520E40
void CCam::LookRight(bool bLookRight) {
    NOTSA_UNREACHABLE();
}

// 0x50A4F0
bool CCam::RotCamIfInFrontCar(const CVector& target, float orientation) {
    auto* const entity = m_pCamTargetEntity;
    if (!entity->GetIsTypeVehicle()) {
        return false;
    }
    auto* const vehicle = entity->AsVehicle();

    const auto& speed         = vehicle->GetMoveSpeed();
    const auto  movingForward = DotProduct(vehicle->GetMatrix().GetForward(), speed) > 0.1f;
    if (speed.SquaredMagnitude2D() > 0.0036f) {
        orientation = std::atan2(-speed.x, speed.y) - DegreesToRadians(90.0f);
    }

    const auto dist  = CVector2D::Dist(m_vecSource, target);
    auto       delta = orientation - m_fHorizontalAngle;
    WrapAngle(delta);
    if (std::abs(delta) > DegreesToRadians(20.0f)
        && movingForward
        && !TheCamera.m_bTransitionState) {
        m_bFixingBeta = true;
    }

    const auto pad = CPad::GetPad(0);
    if (!pad->GetLookBehindForCar() && !pad->GetLookBehindForPed() && !pad->GetLookLeft() && !pad->GetLookRight() && m_nDirectionWasLooking != LOOKING_DIRECTION_FORWARD) {
        TheCamera.m_bCamDirectlyBehind = true;
    }

    if (!m_bFixingBeta && !TheCamera.m_bUseTransitionBeta && !TheCamera.m_bCamDirectlyBehind && !TheCamera.m_bCamDirectlyInFront) {
        return false;
    }

    const bool wasRequested = (TheCamera.m_bCamDirectlyBehind
                            || TheCamera.m_bCamDirectlyInFront
                            || TheCamera.m_bUseTransitionBeta)
                           && &TheCamera.GetActiveCam() == this;
    if (m_bFixingBeta || wasRequested) {
        WellBufferMe(orientation, m_fHorizontalAngle, m_fBetaSpeed, 0.1f, 0.003f, true);
        if (TheCamera.m_bCamDirectlyBehind && &TheCamera.GetActiveCam() == this) {
            m_fHorizontalAngle = orientation;
        }
        if (TheCamera.m_bCamDirectlyInFront && &TheCamera.GetActiveCam() == this) {
            m_fHorizontalAngle = orientation + DegreesToRadians(180.0f);
        }
        if (TheCamera.m_bUseTransitionBeta && &TheCamera.GetActiveCam() == this) {
            m_fHorizontalAngle = m_fTransitionBeta;
        }
        m_vecSource.x = target.x + std::cos(m_fHorizontalAngle) * dist;
        m_vecSource.y = target.y + std::sin(m_fHorizontalAngle) * dist;

        delta = orientation - m_fHorizontalAngle;
        WrapAngle(delta);
        if (std::abs(delta) < DegreesToRadians(2.0f)) {
            m_bFixingBeta = false;
        }
    }
    TheCamera.m_bCamDirectlyBehind  = false;
    TheCamera.m_bCamDirectlyInFront = false;
    return true;
}

// 0x50A850
bool CCam::Using3rdPersonMouseCam() const {
    return CCamera::m_bUseMouse3rdPerson && m_nMode == MODE_FOLLOWPED;
}

// 0x509DC0
bool CCam::GetWeaponFirstPersonOn() {
    return m_pCamTargetEntity && m_pCamTargetEntity->GetIsTypePed() && m_pCamTargetEntity->AsPed()->GetActiveWeapon().m_IsFirstPersonWeaponModeSelected;
}

// inlined -- alpha = vertical angle
void CCam::ClipAlpha() {
    m_fVerticalAngle = std::clamp(
        m_fVerticalAngle,
        DegreesToRadians(-85.5f),
        DegreesToRadians(+60.0f)
    );
}

// 0x509C50 -- beta = horizontal angle
void CCam::ClipBeta() {
    if (m_fHorizontalAngle > PI) {
        m_fHorizontalAngle -= TWO_PI;
    } else if (m_fHorizontalAngle < -PI) {
        m_fHorizontalAngle += TWO_PI;
    }
}

// 0x526FC0
void CCam::Process() {
    NOTSA_UNREACHABLE();
}

// 0x518500
void CCam::ProcessArrestCamOne() {
    NOTSA_UNREACHABLE();
}

// 0x519250
void CCam::ProcessPedsDeadBaby() {
    NOTSA_UNREACHABLE();
}

// 0x50EB70
void CCam::Process_1rstPersonPedOnPC(const CVector& target, float orientation, float speedVar, float speedVarWanted) {
    static auto& v3d_8CCC54   = StaticRef<CVector>(0x8CCC54);
    static auto& byte_B6FFDC  = StaticRef<bool>(0xB6FFDC);
    static auto& v3d_B6FFC4   = StaticRef<CVector>(0xB6FFC4);
    static auto& v3d_B6FFD0   = StaticRef<CVector>(0xB6FFD0);

    if (m_nMode != MODE_SNIPER_RUNABOUT) {
        m_fFOV = 70.0f;
    }

    if (!m_pCamTargetEntity->GetRwObject()) {
        return;
    }

    if (!m_pCamTargetEntity->GetIsTypePed()) {
        m_bResetStatics = false;
        RwCameraSetNearClipPlane(Scene.m_pRwCamera, 0.05f);
        return;
    }

    const auto hier = GetAnimHierarchyFromSkinClump(m_pCamTargetEntity->GetRpClump());
    const auto aIdx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(2)); // todo: enum
    auto&      aMat = RpHAnimHierarchyGetMatrixArray(hier)[aIdx];
    auto*      targetPed = m_pCamTargetEntity->AsPed();

    CVector pointIn = v3d_8CCC54;
    RwV3dTransformPoint(&pointIn, &pointIn, &aMat);
    RwV3d v3dZero{ 0.0f };
    RwMatrixScale(&aMat, &v3dZero, rwCOMBINEPRECONCAT);

    if (m_bResetStatics) {
        // unnecessary entity ped check
        m_fVerticalAngle = 0.0f;
        byte_B6FFDC      = false;
        v3d_B6FFD0.Reset();
        m_fHorizontalAngle            = targetPed->m_fCurrentRotation + DegreesToRadians(90.0f);
        m_bCollisionChecksOn          = true;
        m_fInitialPlayerOrientation   = m_fHorizontalAngle;
        m_vecBufferedPlayerBodyOffset = v3d_B6FFC4 = pointIn;
    }
    m_vecBufferedPlayerBodyOffset.y = pointIn.y;

    if (TheCamera.m_bHeadBob) {
        m_vecBufferedPlayerBodyOffset.x = lerp(
            pointIn.x,
            m_vecBufferedPlayerBodyOffset.x,
            TheCamera.m_fScriptPercentageInterToCatchUp
        );

        m_vecBufferedPlayerBodyOffset.z = lerp(
            pointIn.z,
            m_vecBufferedPlayerBodyOffset.z,
            TheCamera.m_fScriptPercentageInterToCatchUp
        );

        m_vecSource = targetPed->GetMatrix().TransformPoint(m_vecBufferedPlayerBodyOffset);
    } else {
        const auto targetFwd = targetPed->GetForward().Normalized();
        const auto mag       = (pointIn - v3d_B6FFC4).Magnitude2D();

        m_vecSource = targetFwd * mag * 1.23f + targetPed->GetPosition() + CVector{ 0.0f, 0.0f, 0.59f };
    }

    CVector spinePos{};
    targetPed->GetTransformedBonePosition(spinePos, BONE_SPINE1, true);

    // TODO: Put in a function name e.g. 'HandleFreeMouseControl'?
    auto*      pad1   = CPad::GetPad(0);
    const auto fov    = m_fFOV / 80.0f;
    const auto amountMouseMoved = pad1->NewMouseControllerState.GetAmountMouseMoved();

    if (!amountMouseMoved.IsZero()) {
        m_fHorizontalAngle += -3.0f * amountMouseMoved.x * fov * CCamera::m_fMouseAccelHorzntl;
        m_fVerticalAngle += +4.0f * amountMouseMoved.y * fov * CCamera::m_fMouseAccelVertical;
    } else {
        const auto hv = (float)-pad1->LookAroundLeftRight(targetPed);
        const auto vv = (float)pad1->LookAroundUpDown(targetPed);

        m_fHorizontalAngle += sq(hv) / 10000.0f * fov / 17.5f * CTimer::GetTimeStep() * (hv < 0.0f ? -1.0f : 1.0f);
        m_fVerticalAngle += sq(vv) / 22500.0f * fov / 14.0f * CTimer::GetTimeStep() * (vv < 0.0f ? -1.0f : 1.0f);
    }
    ClipBeta();
    ClipAlpha();

    if (const auto* a = targetPed->m_pAttachedTo; targetPed->IsPlayer() && a) {
        // enum?
        switch (targetPed->m_fTurretAngleA) {
        case 0u:
            m_fHorizontalAngle -= a->GetHeading() + DegreesToRadians(90.0f);
            break;
        case 1u:
            m_fHorizontalAngle -= a->GetHeading() + DegreesToRadians(180.0f);
            break;
        case 2u:
            m_fHorizontalAngle -= a->GetHeading() + DegreesToRadians(-90.0f);
            break;
        case 3u:
            m_fHorizontalAngle -= a->GetHeading();
            break;
        default:
            // NOTE(yukani): If this is fired, gimme a call. 0x50F0ED
            NOTSA_UNREACHABLE();
            break;
        }

        // ...
    }
}

// 0x517EA0
void CCam::Process_1stPerson(const CVector& target, float orientation, float speedVar, float speedVarWanted) {
    static auto& s_LastWheelieTime = StaticRef<float>(0x8CCD14);
    // Making sure player doesn't see below ground when flipped.
    // Name is made up cuz I found it funny to name it like that.
    static auto& s_GroundFaultProtection = StaticRef<float>(0xB7004C);

    gbFirstPersonRunThisFrame = true;

    m_fFOV = 70.0f;
    if (!m_pCamTargetEntity->GetRwObject()) {
        return;
    }

    if (m_bResetStatics) {
        m_fVerticalAngle   = 0.0f;
        m_fHorizontalAngle = [&] {
            if (m_pCamTargetEntity->GetIsTypePed()) {
                return m_pCamTargetEntity->AsPed()->m_fCurrentRotation + DegreesToRadians(90.0f);
            } else {
                return orientation;
            }
        }();
        m_fInitialPlayerOrientation = m_fHorizontalAngle;

        s_GroundFaultProtection                 = 0.0f;
        TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
    }

    if (m_pCamTargetEntity->GetIsTypePed()) {
        m_bResetStatics = false;
        return;
    }

    const auto wheelieTime = static_cast<float>(CTimer::GetTimeInMS());
    if (s_LastWheelieTime > wheelieTime) {
        s_LastWheelieTime = 0.0f;
    }

    auto* targetVeh = m_pCamTargetEntity->AsVehicle();
    if (targetVeh->IsBike() && targetVeh->AsBike()->bikeFlags.bWheelieForCamera || TheCamera.m_fAvoidTheGeometryProbsTimer > 0.0f) {
        if (wheelieTime - s_LastWheelieTime >= 3000.0f) {
            s_LastWheelieTime = static_cast<float>(CTimer::GetTimeInMS());
        }

        const auto pad1 = CPad::GetPad();
        if (!pad1->NewState.LeftShoulder2 && !pad1->NewState.RightShoulder2) {
            auto* targetBike = targetVeh->AsBike();
            if (Process_WheelCam(target, orientation, speedVar, speedVarWanted)) {
                if (targetBike->bikeFlags.bWheelieForCamera) {
                    TheCamera.m_fAvoidTheGeometryProbsTimer = 50.0f;
                } else {
                    TheCamera.m_fAvoidTheGeometryProbsTimer -= CTimer::GetTimeStep();
                    targetBike->bikeFlags.bWheelieForCamera = true;
                }
                return;
            }
            TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
            targetBike->bikeFlags.bWheelieForCamera = false;

            s_LastWheelieTime = 0.0f;
        }
    }

    const auto& entityWorldMat = [&] {
        if (auto* t = targetVeh->AsBike(); t->IsBike()) {
            t->CalculateLeanMatrix();
            return t->m_mLeanMatrix;
        } else {
            return targetVeh->GetMatrix();
        }
    }();

    const auto dummyPos = [&] {
        const auto* vehStruct = targetVeh->GetVehicleModelInfo()->GetVehicleStruct();
        return vehStruct->m_avDummyPos[targetVeh->IsBoat() ? DUMMY_LIGHT_FRONT_MAIN : DUMMY_SEAT_FRONT] * CVector{0.0f, 1.0f, 1.0f}; // ignore x
    }() + CVector{ 0.0f, 0.08f, 0.62f };

    m_fFOV = 60.0f;
    m_vecSource = entityWorldMat.TransformVector(dummyPos);
    m_vecSource += targetVeh->GetPosition();

    if (targetVeh->IsBike() && targetVeh->m_pDriver) {
        auto*   targetBike = targetVeh->AsBike();
        CVector neckPos{};

        targetVeh->m_pDriver->GetTransformedBonePosition(neckPos, BONE_NECK, true);
        neckPos += targetBike->GetMoveSpeed() * CTimer::GetTimeStep();

        constexpr auto BIKE_1ST_PERSON_ZOFFSET = 0.15f; // 0x8CC7B4
        m_vecSource.z = neckPos.z + BIKE_1ST_PERSON_ZOFFSET;

        const auto right = CrossProduct(m_vecFront, m_vecUp);
        // right *= flt_8CCD0C; (=1.0f)

        if (!CWorld::GetIsLineOfSightClear(
            CrossProduct(m_vecSource, m_vecSource + right),
            CrossProduct(m_vecSource, m_vecSource - right),
            true,
            false,
            false,
            false
        )) {
            m_vecSource = targetBike->GetPosition();
            m_vecSource.z = neckPos.z + BIKE_1ST_PERSON_ZOFFSET + 0.62f;
        }
    } else if (targetVeh->IsBoat()) {
        m_vecSource.z += 0.5f;
    }

    // todo: refactor
    if (targetVeh->IsUpsideDown()) {
        if (s_GroundFaultProtection >= 0.5f) {
            s_GroundFaultProtection = 0.5f;
        } else {
            s_GroundFaultProtection += 0.03f;
        }
    } else if (s_GroundFaultProtection >= 0.0f) {
        s_GroundFaultProtection = 0.0f;
    } else {
        s_GroundFaultProtection -= 0.03f;
    }
    m_vecSource.z += s_GroundFaultProtection;

    m_vecFront = entityWorldMat.GetForward().Normalized();
    m_vecUp    = entityWorldMat.GetUp().Normalized();
    const auto a = CrossProduct(m_vecFront, m_vecUp).Normalized();
    m_vecUp = CrossProduct(a, m_vecFront).Normalized();

    if (float wl{}; CWaterLevel::GetWaterLevel(m_vecSource, wl, true) && m_vecSource.z < wl - 0.3f) {
        ApplyUnderwaterMotionBlur();
    }
    m_bResetStatics = false;
}

// 0x521500
void CCam::Process_AimWeapon(const CVector&, float, float, float) {
    NOTSA_UNREACHABLE();
}

// 0x512B10
void CCam::Process_AttachedCam() {
    NOTSA_UNREACHABLE();
}

// 0x525E50
void CCam::Process_Cam_TwoPlayer() {
    NOTSA_UNREACHABLE();
}

// 0x519810
void CCam::Process_Cam_TwoPlayer_InCarAndShooting() {
    NOTSA_UNREACHABLE();
}

// 0x513510
void CCam::Process_Cam_TwoPlayer_Separate_Cars() {
    NOTSA_UNREACHABLE();
}

// 0x513BE0
void CCam::Process_Cam_TwoPlayer_Separate_Cars_TopDown() {
    m_fFOV = 80.0f;
    const auto p1 = FindPlayerEntity(PED_TYPE_PLAYER1), p2 = FindPlayerEntity(PED_TYPE_PLAYER2);

    const auto p1p2Centroid = (p1->GetPosition() + p2->GetPosition()) / 2.0f;
    const auto p1p2Distance = DistanceBetweenPoints(p1->GetPosition(), p2->GetPosition());

    auto camHeightMult = std::abs([&] {
        if (FindPlayerVehicle(PED_TYPE_PLAYER1)) {
            return FindPlayerVehicle(PED_TYPE_PLAYER2) ? 1.0f : 0.75f;
        }
        return FindPlayerVehicle(PED_TYPE_PLAYER2) ? 0.75f : 0.45f;
    }() - m_fCameraHeightMultiplier);

    if (const auto s = CTimer::GetTimeStep() / 200.0f; camHeightMult >= s) {
        camHeightMult = (camHeightMult >= 0.0f ? s : -s) + m_fCameraHeightMultiplier;
    }
    m_fCameraHeightMultiplier = camHeightMult;

    const auto v21 = std::max(p1p2Distance + 10.0f, 30.0f);
    m_vecSource.Set(
        p1p2Centroid.x,
        p1p2Centroid.y - v21 * std::sin(0.4f),
        p1p2Centroid.z - v21 * -std::cos(0.4f)
    );
    m_vecFront.Set(0.0f, std::sin(0.4f), -std::cos(0.4f));
    m_vecUp.Set(0.0f, m_vecSource.y, std::sin(0.4f));
    m_vecTargetCoorsForFudgeInter = m_vecSource;
}

// 0x51B850
void CCam::Process_DW_BirdyCam(bool) {
    NOTSA_UNREACHABLE();
}

// 0x51B120
void CCam::Process_DW_CamManCam(bool) {
    NOTSA_UNREACHABLE();
}

// 0x51A740
void CCam::Process_DW_HeliChaseCam(bool) {
    NOTSA_UNREACHABLE();
}

// 0x51C760
void CCam::Process_DW_PlaneCam1(bool) {
    NOTSA_UNREACHABLE();
}

// 0x51CC30
void CCam::Process_DW_PlaneCam2(bool) {
    NOTSA_UNREACHABLE();
}

// 0x51D100
void CCam::Process_DW_PlaneCam3(bool) {
    NOTSA_UNREACHABLE();
}

// 0x51C250
void CCam::Process_DW_PlaneSpotterCam(bool) {
    NOTSA_UNREACHABLE();
}

// 0x50F3F0 - debug
void CCam::Process_Editor(const CVector& target, float orientation, float speedVar, float speedVarWanted) {
    static auto& s_LookAtAngle     = StaticRef<float>(0xB6FFE4);
    static auto& s_DoRenderShadows = StaticRef<bool>(0xB7295A);

    if (m_bResetStatics) {
        m_vecSource.Set(796.0f, -937.0f, 40.0f);
        CEntity::SafeCleanUpRef(m_pCamTargetEntity);
        m_pCamTargetEntity = nullptr;
        m_bResetStatics    = false;
    }
    RwCameraSetNearClipPlane(Scene.m_pRwCamera, 0.3f);
    m_fFOV = 70.0f;

    static constexpr float _90DEG_PER_HOUR_IN_RAD_PER_MIN = 0.02617994f;
    const auto* pad = CPad::GetPad(1);
    m_fHorizontalAngle += pad->GetLeftStickX() * _90DEG_PER_HOUR_IN_RAD_PER_MIN / 19.0f;
    m_fVerticalAngle   += DegreesToRadians(static_cast<float>(pad->GetLeftStickY())) / 50.0f;

    m_fVerticalAngle = std::max(m_fVerticalAngle, DegreesToRadians(85.0f));
    if (m_fVerticalAngle >= DegreesToRadians(-85.0f)) {
        if (pad->IsSquareDown()) {
            s_LookAtAngle += 0.1f;
        } else if (pad->IsCrossDown()) {
            s_LookAtAngle -= 0.1f;
        } else {
            s_LookAtAngle = 0.0f;
        }
    } else {
        m_fVerticalAngle = DegreesToRadians(-85.0f);
    }
    s_LookAtAngle = std::clamp(s_LookAtAngle, -70.0f, 70.0f);

    m_vecFront = (m_pCamTargetEntity ? m_pCamTargetEntity->GetPosition() : m_vecSource - m_vecSource).Normalized();
    m_vecSource += s_LookAtAngle * m_vecFront;
    m_vecSource.z = std::min(m_vecSource.z, -450.0f);

    if (pad->IsRightShoulder2Pressed()) {
        FindPlayerEntity()->Teleport(m_vecSource, false);
    }

    const auto ClampByLoop = [](float& value, float min, float max) {
        while (value > max) {
            value -= 1.0f;
        }
        while (value < min) {
            value += 1.0f;
        }
    };
    ClampByLoop(m_vecSource.x, 5.0f, 115.0f);
    ClampByLoop(m_vecSource.y, 5.0f, 115.0f);

    GetVectorsReadyForRW();

    if (!pad->IsLeftShockPressed() && s_DoRenderShadows) {
        CShadows::StoreShadowToBeRendered(
            eShadowType::SHADOW_ADDITIVE,
            gpShadowExplosionTex,
            m_vecSource,
            {12.0f, 0.0f},
            {0.0f, -12.0f},
            128,
            128,
            128,
            128,
            1000.0f,
            false,
            1.0f,
            nullptr,
            false
        );
    }

    if (CHud::m_Wants_To_Draw_Hud) {
        NOTSA_LOG_DEBUG("CamX: {:0.3f} CamY: {:0.3f}  CamZ:  {:0.3f}", m_vecSource.x, m_vecSource.y, m_vecSource.z);
        NOTSA_LOG_DEBUG("Frontx: {:0.3f}, Fronty: {:0.3f}, Frontz: {:0.3f} ", m_vecFront.x, m_vecFront.y, m_vecFront.z);
        NOTSA_LOG_DEBUG("LookAT: {:0.3f}, LookAT: {:0.3f}, LookAT: {:0.3f} ", m_vecSource.x + m_vecFront.x, m_vecSource.y + m_vecFront.y, m_vecSource.z + m_vecFront.z);
    }
}

// 0x51D470
void CCam::Process_Fixed(const CVector& target, float orientation, float speedVar, float speedVarWanted) {
    if (m_nDirectionWasLooking != 3) {
        m_nDirectionWasLooking = 3; // todo: enum
    }

    m_vecSource = m_vecCamFixedModeSource;
    m_vecFront = (target - m_vecSource).Normalized();
    m_vecTargetCoorsForFudgeInter = target;
    GetVectorsReadyForRW();

    // inlined?
    const auto a = CrossProduct(
        m_vecFront,
        (m_vecCamFixedModeUpOffSet + CVector{ 0.0f, 0.0f, 1.0f }).Normalized()
    ).Normalized();
    m_vecUp = CrossProduct(
        a,
        m_vecFront
    );
    m_fFOV = 70.0f;

    if (float wl{}; CWaterLevel::GetWaterLevel(m_vecSource, wl, true) && m_vecSource.z < wl) {
        ApplyUnderwaterMotionBlur();
    }

    if (gAllowScriptedFixedCameraCollision) {
        const auto savedIgnoreEntity = CWorld::pIgnoreEntity;

        CWorld::pIgnoreEntity = FindPlayerVehicle();
        CVector out{};
        float   outDist{1.0f};
        if (TheCamera.ConeCastCollisionResolve(m_vecSource, target, out, 2.0f, 0.1f, outDist)) {
            m_vecSource.y = out.y;
            m_vecSource.z = out.z;
        }

        CWorld::pIgnoreEntity = savedIgnoreEntity;
    }
}

// 0x5B25F0
void CCam::Process_FlyBy(const CVector&, float, float, float) {
    NOTSA_UNREACHABLE();
}

// 0x50A0A0 - Rounds `value` to `digits` decimal places
static float RoundToDecimals(float value, int32 digits) {
    auto scaled = std::pow(10.0, digits + 1) * value;
    scaled      = (value >= 0.0f ? scaled + 5.0 : scaled - 5.0) * (double)0.1f;
    double whole;
    std::modf(scaled, &whole);
    return (float)(whole / std::pow(10.0, digits));
}

// 0x50A120
static void RoundToDecimals(CVector& v, int32 digits) {
    v.x = RoundToDecimals(v.x, digits);
    v.y = RoundToDecimals(v.y, digits);
    v.z = RoundToDecimals(v.z, digits);
}

// Per-vehicle-type follow-car camera settings (see `camSetIdx` in `Process_FollowCar_SA`)
struct tCarCamSettings {               // 0x8CC600, stride 0x3C
    float TargetOffsetZ;               // 0x00 - Multiplier of the col model's height
    float DefaultDistance;             // 0x04
    float TargetOffsetZSub;            // 0x08
    float MinDistanceMult;             // 0x0C
    float CloseDistance;               // 0x10
    float AlphaSmoothing;              // 0x14
    float AlphaMaxSpeed;               // 0x18
    float field_1C;
    float StickSmoothing;              // 0x20
    float StickMaxSpeed;               // 0x24
    float BetaSmoothing;               // 0x28
    float BetaMaxSpeed;                // 0x2C
    float StickMult;                   // 0x30
    float MaxAlphaUp;                  // 0x34 (rad)
    float MaxAlphaDown;                // 0x38 (rad)
};
VALIDATE_SIZE(tCarCamSettings, 0x3C);
static inline auto& s_CarCamSettings = StaticRef<std::array<tCarCamSettings, 7>>(0x8CC600);

// Indexed by `CCamera::GetArrPosForVehicleType`
static inline auto& s_CarZoomOneAlphaOffset   = StaticRef<std::array<float, 5>>(0x8CC41C);
static inline auto& s_CarZoomTwoAlphaOffset   = StaticRef<std::array<float, 5>>(0x8CC430);
static inline auto& s_CarZoomThreeAlphaOffset = StaticRef<std::array<float, 5>>(0x8CC444);

static inline auto& s_CarCamTrailerOrPassengerBlend = StaticRef<float>(0xB7011C);
static inline auto& s_CarCamMouseLookTimer          = StaticRef<float>(0xB70118);
static inline auto& s_CarCamSpecialAlphaReached     = StaticRef<bool>(0xB70114);
static inline auto& s_CarCamLastAlpha               = StaticRef<float>(0x8CCEB0);
static inline auto& s_CarCamLastBeta                = StaticRef<float>(0x8CCEA8);
static inline auto& s_CarCamLastTargetPos           = StaticRef<CVector>(0xB6F018);
extern eCamMode& gCameraMode; // Camera.cpp
static inline auto& s_CarCamVehicleIsBig            = StaticRef<bool>(0x9655E5); // TODO: Unknown usage, set for `bIsBig` vehicles

// 0x5245B0
void CCam::Process_FollowCar_SA(const CVector& target, float orientation, float speedVar, float speedVarWanted, bool scriptControlled) {
    if (!m_pCamTargetEntity->GetIsTypeVehicle()) {
        return;
    }
    const auto veh = m_pCamTargetEntity->AsVehicle();

    CVector targetPos = target;
    auto    pad       = CPad::GetPad(0);
    if (veh->m_pDriver && veh->m_pDriver->m_nPedType == PED_TYPE_PLAYER2) {
        pad = CPad::GetPad(1);
    }

    TheCamera.ApplyVehicleCameraTweaks(veh);

    // Find out which settings to use
    const auto camSetIdx = [veh]() -> int32 {
        switch (veh->GetModelIndex()) {
        case MODEL_RCBANDIT:
        case MODEL_RCBARON:
        case MODEL_RCTIGER:
        case MODEL_RCCAM:
            return 5;
        case MODEL_RCRAIDER:
        case MODEL_RCGOBLIN:
            return 6;
        }
        if (veh->IsBike() || veh->IsSubQuad()) {
            return 1;
        }
        switch (veh->m_nVehicleSubType) {
        case VEHICLE_TYPE_HELI:
            return 2;
        case VEHICLE_TYPE_PLANE:
            if (veh->GetModelIndex() == MODEL_HYDRA && veh->AsAutomobile()->m_wMiscComponentAngle >= CPlane::HARRIER_NOZZLE_SWITCH_LIMIT) {
                return 2; // Hovering Hydra acts like a heli
            }
            return veh->GetModelIndex() == MODEL_VORTEX ? 0 : 3;
        case VEHICLE_TYPE_BOAT:
            return 4;
        default:
            return 0;
        }
    }();
    const auto& cfg = s_CarCamSettings[camSetIdx];

    auto dist = TheCamera.m_fCarZoomSmoothed + cfg.DefaultDistance;

    int32 arrPos = 0;
    TheCamera.GetArrPosForVehicleType((eVehicleType)veh->GetVehicleAppearance(), arrPos); // NOTE: R* passes the appearance here
    auto extraAlpha = 0.0f;
    if (veh->GetStatus() == STATUS_REMOTE_CONTROLLED) {
        extraAlpha = s_CarZoomTwoAlphaOffset[arrPos];
    } else {
        switch (TheCamera.m_nCarZoom) {
        case 1: extraAlpha = s_CarZoomOneAlphaOffset[arrPos]; break;
        case 2: extraAlpha = s_CarZoomTwoAlphaOffset[arrPos]; break;
        case 3: extraAlpha = s_CarZoomThreeAlphaOffset[arrPos]; break;
        }
    }

    const auto& vehBB  = veh->GetColModel()->GetBoundingBox();
    auto        height = vehBB.m_vecMax.z;
    auto        length = std::abs(vehBB.m_vecMin.y) * 2.0f;

    if (const auto trailer = veh->m_pVehicleBeingTowed) {
        // Blend in the trailer
        if (s_CarCamTrailerOrPassengerBlend < 1.0f) {
            s_CarCamTrailerOrPassengerBlend = std::min(1.0f, s_CarCamTrailerOrPassengerBlend + CTimer::GetTimeStep() * 0.02f);
        }
        const auto& trailerBB = trailer->GetColModel()->GetBoundingBox();
        length += (trailerBB.m_vecMax - trailerBB.m_vecMin).Magnitude() * 0.5f * s_CarCamTrailerOrPassengerBlend;

        const auto trailerHeight = trailer->GetColModel()->GetBoundingBox().m_vecMax.z;
        height += (std::max(height, trailerHeight) - height) * s_CarCamTrailerOrPassengerBlend;

        const auto t = s_CarCamTrailerOrPassengerBlend * 0.5f;
        targetPos    = trailer->GetPosition() * t + targetPos * (1.0f - t);
    } else if (veh->IsSubBike() || veh->IsSubQuad()) {
        // Blend in the passenger
        if (veh->m_apPassengers[0]) {
            if (s_CarCamTrailerOrPassengerBlend < 1.0f) {
                s_CarCamTrailerOrPassengerBlend = std::min(1.0f, s_CarCamTrailerOrPassengerBlend + CTimer::GetTimeStep() * 0.02f);
            }
        } else if (s_CarCamTrailerOrPassengerBlend > 0.0f) {
            s_CarCamTrailerOrPassengerBlend = std::max(0.0f, s_CarCamTrailerOrPassengerBlend - CTimer::GetTimeStep() * 0.02f);
        }
        height += s_CarCamTrailerOrPassengerBlend * 0.4f;
    } else {
        s_CarCamTrailerOrPassengerBlend = 0.0f;
    }

    const auto tweakedLength = TheCamera.m_fCurrentTweakDistance * length;
    dist += tweakedLength;
    auto minDist = tweakedLength * cfg.MinDistanceMult;

    if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI && veh->GetStatus() != STATUS_REMOTE_CONTROLLED) {
        targetPos += veh->GetUp() * 0.6f * height;
    } else {
        const auto zOffset = height * cfg.TargetOffsetZ - cfg.TargetOffsetZSub;
        if (zOffset > 0.0f) {
            targetPos.z += zOffset;
            dist        += zOffset;
            extraAlpha  += 0.3f / dist * zOffset;
        }
    }
    targetPos.z *= TheCamera.m_fCurrentTweakAltitude; // NOTE: R* quirk, it's always 1.0
    extraAlpha  += TheCamera.m_fCurrentTweakAngle;

    auto closeDist = cfg.CloseDistance;
    if (TheCamera.m_nCarZoom == 1 && (camSetIdx == 0 || camSetIdx == 1)) {
        closeDist *= 0.65f;
    }
    closeDist = std::max(dist, closeDist);

    m_fCaMaxDistance = dist;
    m_fCaMinDistance = 3.5f;

    // Speed up => Wider FOV
    if (m_bResetStatics) {
        m_fFOV = 70.0f;
    } else {
        if (veh->IsSubAutomobile() || veh->IsSubBike()) {
            const auto fwdSpeed = DotProduct(veh->m_vecMoveSpeed, veh->GetForward());
            if (fwdSpeed > 0.4f) {
                m_fFOV += (fwdSpeed - 0.4f) * CTimer::GetTimeStep();
            }
        }
        if (m_fFOV > 70.0f) {
            m_fFOV = std::pow(0.98f, CTimer::GetTimeStep()) * (m_fFOV - 70.0f) + 70.0f;
        }
        if (m_fFOV > 100.0f) {
            m_fFOV = 100.0f;
        } else if (m_fFOV < 70.0f) {
            m_fFOV = 70.0f;
        }
    }

    if (m_bResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront) {
        m_bResetStatics           = false;
        m_bRotating               = false;
        m_bCollisionChecksOn      = true;
        TheCamera.m_bResetOldMatrix = true;

        if (!TheCamera.m_bJustCameOutOfGarage && !scriptControlled) {
            m_fVerticalAngle   = 0.0f;
            m_fHorizontalAngle = veh->GetHeading() - HALF_PI;
            if (TheCamera.m_bCamDirectlyInFront) {
                m_fHorizontalAngle += PI;
            }
        }

        m_fBetaSpeed  = 0.0f;
        m_fAlphaSpeed = 0.0f;
        m_fDistance   = 1000.0f;

        m_vecFront = CVector{
            -(std::cos(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
            -(std::sin(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
            std::sin(m_fVerticalAngle)
        };
        m_avecTargetHistoryPos[0] = targetPos - m_vecFront * closeDist;
        m_anTargetHistoryTime[0]  = CTimer::GetTimeInMS();
        m_avecTargetHistoryPos[1] = targetPos - m_vecFront * dist;
        m_nCurrentHistoryPoints   = 0;

        if (!TheCamera.m_bJustCameOutOfGarage && !scriptControlled) {
            m_fVerticalAngle = -extraAlpha;
        }
    }

    // Where the camera wants to be: behind the vehicle (or in the direction it's moving)
    m_vecFront = targetPos - m_avecTargetHistoryPos[0];
    m_vecFront.Normalise();
    auto curDist = (targetPos - m_avecTargetHistoryPos[1]).Magnitude();

    auto beta = std::atan2(-m_vecFront.x, m_vecFront.y) - HALF_PI;
    if (beta < -PI) {
        beta += TWO_PI;
    }

    auto wantedBeta = beta;
    if (veh->m_vecMoveSpeed.Magnitude2D() > 0.02f) {
        wantedBeta = std::atan2(-veh->m_vecMoveSpeed.x, veh->m_vecMoveSpeed.y) - HALF_PI;
    }
    if (wantedBeta > beta + PI) {
        wantedBeta -= TWO_PI;
    } else if (wantedBeta < beta - PI) {
        wantedBeta += TWO_PI;
    }

    // Swing behind the vehicle based on how fast it's moving sideways
    {
        const auto maxStep  = CTimer::GetTimeStep() * cfg.BetaMaxSpeed;
        const auto fwdSpeed = DotProduct(veh->m_vecMoveSpeed, m_vecFront);
        const auto latSpeed = (veh->m_vecMoveSpeed - m_vecFront * fwdSpeed).Magnitude();
        const auto t        = std::min(1.0f, CTimer::GetTimeStep() * cfg.BetaSmoothing * latSpeed);
        beta += std::clamp((wantedBeta - beta) * t, -maxStep, maxStep);
    }
    if (beta > m_fHorizontalAngle + PI) {
        beta -= TWO_PI;
    } else if (beta < m_fHorizontalAngle - PI) {
        beta += TWO_PI;
    }
    const auto betaSpeedWanted = (beta - m_fHorizontalAngle) / std::max(1.0f, CTimer::GetTimeStep());

    auto alpha = std::asin(std::clamp(m_vecFront.z, -1.0f, 1.0f));

    if (curDist < dist && dist > minDist) {
        dist = std::max(minDist, curDist);
    }

    // Don't let the camera go under the ground (when on a slope)
    auto maxAlpha = cfg.MaxAlphaUp;
    if (veh->m_vecMoveSpeed.SquaredMagnitude() < 0.04f
        && (!veh->IsBike() || veh->AsBike()->m_nNoOfContactWheels >= 4)
        && !veh->IsSubHeli()
        && (!veh->IsSubPlane() || veh->AsAutomobile()->m_nNumContactWheels != 0)
    ) {
        auto right = CrossProduct(veh->GetForward(), CVector{ 0.0f, 0.0f, 1.0f });
        right.Normalise();
        auto up = CrossProduct(right, veh->GetForward());
        up.Normalise();
        if (DotProduct(up, m_vecFront) > 0.0f) {
            const auto& bb = veh->GetColModel()->GetBoundingBox();

            const auto heightAboveRoad = targetPos.z - veh->GetPosition().z + veh->GetHeightAboveRoad();

            const auto relHeading = std::abs(std::sin(m_fHorizontalAngle - (veh->GetHeading() - HALF_PI)));
            const auto angle      = std::asin(relHeading);
            const auto extent     = angle <= std::atan2(bb.m_vecMax.x, -bb.m_vecMin.y)
                ? (1.5f - bb.m_vecMin.y) / std::cos(angle)
                : (bb.m_vecMax.x + 1.2f) / std::cos(std::max(0.0f, HALF_PI - angle));

            const auto& mat = veh->GetMatrix();
            {
                const auto& fwd   = mat.GetForward();
                const auto  pitch = std::atan2(fwd.z, CVector2D{ fwd }.Magnitude());
                maxAlpha = std::cos(m_fHorizontalAngle - (veh->GetHeading() - HALF_PI)) * pitch + std::atan2(heightAboveRoad, extent * 1.2f);
            }
            if (veh->IsAutomobile() && veh->AsAutomobile()->m_nNumContactWheels > 1 && std::abs(DotProduct(veh->m_vecTurnSpeed, mat.GetForward())) < 0.05f) {
                const auto& right = mat.GetRight();
                const auto  roll  = std::atan2(right.z, CVector2D{ right }.Magnitude());
                maxAlpha += std::cos(m_fHorizontalAngle - (veh->GetHeading() - HALF_PI) + HALF_PI) * roll;
            }
        }
    }

    alpha -= extraAlpha;
    if (alpha > maxAlpha) {
        alpha = maxAlpha;
    } else if (alpha < -cfg.MaxAlphaDown) {
        alpha = -cfg.MaxAlphaDown;
    }

    const auto maxAlphaStep = CTimer::GetTimeStep() * cfg.AlphaMaxSpeed;
    const auto alphaStep    = std::clamp((1.0f - std::pow(cfg.AlphaSmoothing, CTimer::GetTimeStep())) * (alpha - m_fVerticalAngle), -maxAlphaStep, maxAlphaStep);

    // Stick input
    auto       stickBeta  = (float)-pad->AimWeaponLeftRight(nullptr);
    auto       stickAlpha = CCamera::m_bUseMouse3rdPerson ? 0.0f : (float)pad->AimWeaponUpDown(nullptr);
    const auto fovMult    = m_fFOV / 80.0f;
    stickBeta  = stickBeta * (std::abs(stickBeta) * (fovMult / 14.0f)) * 0.007f * 0.007f;
    stickAlpha = stickAlpha * (fovMult * (3.0f / 70.0f) * std::abs(stickAlpha)) * 0.007f * 0.007f;

    bool isSpecialVehicle = true; // Vehicles with stick controlled parts
    switch (veh->GetModelIndex()) {
    case MODEL_PACKER:
    case MODEL_DOZER:
    case MODEL_DUMPER:
    case MODEL_CEMENT:
    case MODEL_ANDROM:
    case MODEL_HYDRA:
    case MODEL_TOWTRUCK:
    case MODEL_FORKLIFT:
    case MODEL_TRACTOR:
        stickAlpha = 0.0f;
        break;
    case MODEL_RCTIGER:
        stickBeta  = 0.0f;
        stickAlpha = 0.0f;
        break;
    default:
        if (veh->IsAutomobile() && veh->handlingFlags.bHydraulicInst) {
            stickBeta  = 0.0f;
            stickAlpha = 0.0f;
        } else {
            isSpecialVehicle = false;
        }
        break;
    }
    if (gCameraDirection != 3) {
        stickAlpha = 0.0f;
        stickBeta  = 0.0f;
    }

    if (camSetIdx == 0 && std::abs((float)pad->GetSteeringUpDown()) > 120.0f && veh->m_pDriver) {
        if (const auto task = veh->m_pDriver->GetTaskManager().GetActiveTask(); task && task->GetTaskType() != TASK_COMPLEX_LEAVE_CAR) {
            const auto steerUD = (float)pad->GetSteeringUpDown();
            stickAlpha += m_fFOV / 80.0f * (3.0f / 70.0f) * std::abs(steerUD) * steerUD * 0.007f * 0.007f * 0.5f;
        }
    }
    if (stickAlpha > 0.0f) {
        stickAlpha *= 0.5f;
    }

    // Mouse input
    bool usingMouse = false;
    if (CCamera::m_bUseMouse3rdPerson && !pad->DisablePlayerControls) {
        const auto mouseAlpha = CPad::NewMouseControllerState.m_AmountMoved.y * 2.0f;
        const auto mouseBeta  = CPad::NewMouseControllerState.m_AmountMoved.x * -2.0f;
        const auto mouseSteer = veh->IsSubPlane() || veh->IsSubHeli()
            ? CVehicle::m_bEnableMouseFlying
            : CVehicle::m_bEnableMouseSteering;
        if ((mouseBeta == 0.0f && mouseAlpha == 0.0f) || (!pad->NewState.m_bVehicleMouseLook && mouseSteer)) {
            if (s_CarCamMouseLookTimer > 0.0f) {
                m_fBetaSpeed  = 0.0f;
                m_fAlphaSpeed = 0.0f;
                stickAlpha    = 0.0f;
                stickBeta     = 0.0f;
                alpha         = m_fVerticalAngle;
                s_CarCamMouseLookTimer = std::max(0.0f, s_CarCamMouseLookTimer - CTimer::GetTimeStep());
                usingMouse    = true;
            }
        } else {
            const auto mult = m_fFOV / 80.0f;
            stickAlpha    = mouseAlpha * mult * CCamera::m_fMouseAccelHorzntl;
            stickBeta     = mouseBeta * mult * CCamera::m_fMouseAccelHorzntl;
            m_fBetaSpeed  = 0.0f;
            m_fAlphaSpeed = 0.0f;
            alpha         = m_fVerticalAngle;
            s_CarCamMouseLookTimer = 1.0f * 50.0f;
            usingMouse    = true;
        }
    }

    // Look down at the passenger prostitute
    if (const auto passenger = veh->m_apPassengers[0]) {
        if (const auto task = passenger->GetTaskManager().GetActiveTask(); task && task->GetTaskType() == TASK_COMPLEX_PROSTITUTE_SOLICIT) {
            if (static_cast<CTaskComplexProstituteSolicit*>(task)->bMoveCameraDown) {
                stickAlpha = maxAlpha - 0.1f > m_fVerticalAngle
                    ? CTimer::GetTimeStep() * 0.0035f
                    : 0.0f;
            }
        }
    }

    // Slowly move the camera back to the default height for vehicles with stick controlled parts
    if (isSpecialVehicle) {
        if (gCameraMode != MODE_CAM_ON_A_STRING) {
            s_CarCamSpecialAlphaReached = false;
        }
        if (gCameraMode != MODE_CAM_ON_A_STRING || !s_CarCamSpecialAlphaReached) {
            if (std::abs(extraAlpha + m_fVerticalAngle) > 0.05f) {
                stickAlpha = (-extraAlpha - m_fVerticalAngle) * 0.05f;
            } else {
                s_CarCamSpecialAlphaReached = true;
            }
        } else {
            s_CarCamSpecialAlphaReached = true;
        }
    }

    stickAlpha *= cfg.StickMult;
    stickBeta  *= cfg.StickMult;

    const auto smoothing = std::pow(cfg.StickSmoothing, CTimer::GetTimeStep());
    const auto maxSpeed  = cfg.StickMaxSpeed;

    // Process beta (horizontal angle)
    m_fBetaSpeed = std::clamp(stickBeta + betaSpeedWanted, -maxSpeed, maxSpeed) * (1.0f - smoothing) + smoothing * m_fBetaSpeed;
    if (std::abs(m_fBetaSpeed) < 0.0001f) {
        m_fBetaSpeed = 0.0f;
    }
    m_fHorizontalAngle += usingMouse ? stickBeta : CTimer::GetTimeStep() * m_fBetaSpeed;
    if (TheCamera.m_bJustCameOutOfGarage) {
        m_fHorizontalAngle = CGeneral::GetATanOfXY(m_vecFront.x, m_vecFront.y) + PI;
    }
    ClipBeta();

    // Process alpha (vertical angle)
    if (camSetIdx <= 1 && alpha < m_fVerticalAngle && curDist >= dist) {
        const auto numContactWheels = [veh]() -> int32 {
            if (veh->IsAutomobile()) {
                return veh->AsAutomobile()->m_nNumContactWheels;
            }
            if (veh->IsBike()) {
                return veh->AsBike()->m_nNoOfContactWheels;
            }
            return 0;
        }();
        if (numContactWheels > 1) {
            stickAlpha += (alpha - m_fVerticalAngle) * 0.075f;
        }
    }
    m_fAlphaSpeed = (1.0f - smoothing) * stickAlpha + smoothing * m_fAlphaSpeed;
    {
        const auto maxAlphaSpeed = stickAlpha > 0.0f ? maxSpeed * 0.5f : maxSpeed;
        m_fAlphaSpeed = std::clamp(m_fAlphaSpeed, -maxAlphaSpeed, maxAlphaSpeed);
    }
    if (std::abs(m_fAlphaSpeed) < 0.0001f) {
        m_fAlphaSpeed = 0.0f;
    }
    if (usingMouse) {
        alpha            += stickAlpha;
        m_fVerticalAngle += stickAlpha;
    } else {
        alpha            += CTimer::GetTimeStep() * m_fAlphaSpeed;
        m_fVerticalAngle += alphaStep; // NOTE: R* uses the smoothed step here, not the speed above
    }
    if (m_fVerticalAngle > maxAlpha) {
        m_fVerticalAngle = maxAlpha;
        m_fAlphaSpeed    = 0.0f;
    } else if (-cfg.MaxAlphaDown > m_fVerticalAngle) {
        m_fVerticalAngle = -cfg.MaxAlphaDown;
        m_fAlphaSpeed    = 0.0f;
    }

    // Don't let tiny changes through
    if (std::abs(s_CarCamLastAlpha - m_fVerticalAngle) < 0.0001f) {
        m_fVerticalAngle = s_CarCamLastAlpha;
    }
    s_CarCamLastAlpha = m_fVerticalAngle;
    if (std::abs(s_CarCamLastBeta - m_fHorizontalAngle) < 0.0001f) {
        m_fHorizontalAngle = s_CarCamLastBeta;
    }
    s_CarCamLastBeta = m_fHorizontalAngle;

    m_vecFront = CVector{
        -(std::cos(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
        -(std::sin(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
        std::sin(m_fVerticalAngle)
    };
    RoundToDecimals(m_vecSource, 4); // NOTE: R* rounds the old source here
    GetVectorsReadyForRW();
    TheCamera.m_bCamDirectlyBehind  = false;
    TheCamera.m_bCamDirectlyInFront = false;
    m_vecSource = targetPos - m_vecFront * dist;

    // Update the history with the wanted (not the actual) angles
    alpha += extraAlpha;
    m_vecTargetCoorsForFudgeInter = targetPos;
    m_avecTargetHistoryPos[2]     = m_avecTargetHistoryPos[0];
    {
        const auto cosAlpha = std::cos(alpha);
        const CVector front{
            -(std::cos(m_fHorizontalAngle) * cosAlpha),
            -(std::sin(m_fHorizontalAngle) * cosAlpha),
            std::sin(alpha)
        };
        m_avecTargetHistoryPos[0] = targetPos - front * closeDist;
        m_avecTargetHistoryPos[1] = targetPos - front * dist;
    }

    CCamera::SetColVarsVehicle((eVehicleType)camSetIdx, TheCamera.m_nCarZoom); // NOTE: R* passes the settings index here
    if (gCameraDirection == 3) {
        CWorld::pIgnoreEntity           = veh;
        TheCamera.m_nExtraEntitiesCount = 0;
        TheCamera.CameraVehicleModeSpecialCases(veh);
        if (veh->vehicleFlags.bIsBig) {
            s_CarCamVehicleIsBig = true;
        }
        TheCamera.CameraColDetAndReact(&m_vecSource, &targetPos);
        TheCamera.ImproveNearClip(veh, nullptr, &m_vecSource, &targetPos);
        CWorld::pIgnoreEntity = nullptr;
        RoundToDecimals(m_vecSource, 4);
    }
    TheCamera.m_bCamDirectlyBehind  = false;
    TheCamera.m_bCamDirectlyInFront = false;
    RoundToDecimals(m_vecSource, 4);
    GetVectorsReadyForRW();

    s_CarCamLastTargetPos = targetPos;
}

// 0x50F970
void CCam::Process_FollowPedWithMouse(const CVector&, float, float, float) {
    NOTSA_UNREACHABLE();
}

// Per-area (outside/interior) follow-ped camera settings
struct tPedCamSettings {               // 0x8CC548, stride 0x3C
    float TargetOffsetZ;               // 0x00
    float DefaultDistance;             // 0x04
    float DefaultAlpha;                // 0x08
    float MinDistance;                 // 0x0C
    float MaxDistance;                 // 0x10
    float AlphaSmoothing;              // 0x14
    float AlphaMaxSpeed;               // 0x18
    float field_1C;
    float StickSmoothing;              // 0x20
    float StickMaxSpeed;               // 0x24
    float BetaRotationSpeed;           // 0x28
    float BetaMaxRotation;             // 0x2C
    float field_30;
    float MaxAlphaUp;                  // 0x34 (rad)
    float MaxAlphaDown;                // 0x38 (rad)
};
VALIDATE_SIZE(tPedCamSettings, 0x3C);
static inline auto& s_PedCamSettings = StaticRef<std::array<tPedCamSettings, 2>>(0x8CC548);

static inline auto& s_PedCamLastDistance   = StaticRef<float>(0xB6EC50);
static inline auto& s_PedCamForceBehind    = StaticRef<bool>(0xB6EC54);
static inline auto& s_PedCamScriptTarget   = StaticRef<CVector>(0x8CCC3C);
static inline auto& s_PedCamScriptVelocity = StaticRef<CVector>(0xB6EC7C);

// 0x522D40
void CCam::Process_FollowPed_SA(const CVector& target, float orientation, float speedVar, float speedVarWanted, bool scriptControlled) {
    if (!m_pCamTargetEntity->GetIsTypePed() || !m_pCamTargetEntity->AsPed()->IsPlayer()) {
        return;
    }
    const auto ped = m_pCamTargetEntity->AsPed();
    auto       pad = CPad::GetPad(0);
    if (ped->m_nPedType == PED_TYPE_PLAYER2) {
        pad = CPad::GetPad(1);
    }

    CVector    targetPos  = target;
    const auto isInterior = CGame::currArea != AREA_CODE_NORMAL_WORLD;
    const auto& cfg       = s_PedCamSettings[isInterior ? 1 : 0];

    auto defaultDist = cfg.DefaultDistance;
    if (!ped->bIsStanding && TheCamera.m_nPedZoom == 3 && ped->GetIntelligence()->GetUsingParachute()) {
        defaultDist += defaultDist;
    }
    auto       dist    = TheCamera.m_fPedZoomSmoothed + defaultDist;
    auto       minDist = cfg.MinDistance;
    const auto maxDist = cfg.MaxDistance;
    if (dist > s_PedCamLastDistance) {
        minDist = dist;
    }
    s_PedCamLastDistance = dist;

    auto baseAlpha = cfg.DefaultAlpha;
    switch (TheCamera.m_nPedZoom) {
    case 1: baseAlpha += m_fTargetZoomOneZExtra; break;
    case 2: baseAlpha += isInterior ? m_fTargetZoomTwoInteriorZExtra : m_fTargetZoomTwoZExtra; break;
    case 3: baseAlpha += m_fTargetZoomThreeZExtra; break;
    }

    // Swimming/jetpacking turns the camera faster
    float extraAlpha    = 0.0f; // [esp+0x44]
    float turnSpeedMult = 0.0f; // [esp+0x38]
    if (const auto swim = ped->GetIntelligence()->GetTaskSwim()) {
        turnSpeedMult = 1.0f;
        if (swim->m_nSwimState != SWIM_UNDERWATER_SPRINTING) {
            extraAlpha = 0.5f;
        }
    } else if (ped->GetIntelligence()->GetTaskJetPack()) {
        turnSpeedMult = 0.5f;
        if (!ped->bIsStanding) {
            extraAlpha = 3.0f;
        }
    }

    // Blend the FOV back to 70
    if (!TheCamera.m_bTransitionState) {
        if (m_bResetStatics) {
            m_fFOV = 70.0f;
        } else {
            const auto step = CTimer::GetTimeStep() * 1.0f;
            if (m_fFOV + step < 70.0f) {
                m_fFOV += step;
            } else if (m_fFOV - step > 70.0f) {
                m_fFOV -= step;
            } else {
                m_fFOV = 70.0f;
            }
        }
    }

    targetPos.z += cfg.TargetOffsetZ;
    const auto closeDist = std::min(dist, maxDist); // [esp+0x40]

    if (m_bResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront || scriptControlled) {
        if (scriptControlled) {
            s_PedCamScriptTarget   = ped->GetPosition();
            s_PedCamScriptVelocity = CVector{};
            targetPos              = ped->GetPosition();
            targetPos.z           += cfg.TargetOffsetZ;
        }

        TheCamera.ResetDuckingSystem(ped);
        m_bRotating          = false;
        s_PedCamForceBehind  = false;
        m_bCollisionChecksOn = true;

        if (!TheCamera.m_bJustCameOutOfGarage && !scriptControlled) {
            m_fHorizontalAngle = ped->GetHeading() - HALF_PI;
            if (TheCamera.m_bCamDirectlyInFront) {
                m_fHorizontalAngle += PI;
            }
        }
        m_fBetaSpeed  = 0.0f;
        m_fAlphaSpeed = 0.0f;
        m_fDistance   = 1000.0f;
        if (dist == TheCamera.m_fPedZoomBase) {
            TheCamera.m_fPedZoomSmoothed = TheCamera.m_fPedZoomTotal;
            dist                         = TheCamera.m_fPedZoomTotal;
        }

        if (!TheCamera.m_bJustCameOutOfGarage && !scriptControlled) {
            m_fVerticalAngle = 0.0f;
            if (ped->bIsStanding) {
                m_fVerticalAngle = -std::asin(std::clamp(DotProduct(ped->field_578, ped->GetForward()), -1.0f, 1.0f));
            }
        }

        m_vecFront = CVector{
            -(std::cos(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
            -(std::sin(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
            std::sin(m_fVerticalAngle)
        };
        m_avecTargetHistoryPos[0] = targetPos - m_vecFront * closeDist;
        m_anTargetHistoryTime[0]  = CTimer::GetTimeInMS();
        m_avecTargetHistoryPos[1] = targetPos - m_vecFront * dist;
        m_nCurrentHistoryPoints   = 0;

        if (!TheCamera.m_bJustCameOutOfGarage && !scriptControlled) {
            m_fVerticalAngle = -baseAlpha;
            const auto swim  = ped->GetIntelligence()->GetTaskSwim();
            if (swim && swim->m_nSwimState != SWIM_UNDERWATER_SPRINTING) {
                m_fVerticalAngle += -DegreesToRadians(15.0f); // 0x862F38
            } else if (ped->GetIntelligence()->GetTaskJetPack()) {
                m_fVerticalAngle += -DegreesToRadians(20.0f); // 0x862F40
            }
        }
        CPad::GetPad(0)->ClearMouseHistory();
    } else if (const auto standingOn = ped->m_standingOnEntity) {
        // Moving along with a train
        const auto IsTrain = [](CEntity* e) { return e && e->GetIsTypeVehicle() && e->AsVehicle()->IsTrain(); };
        if (IsTrain(standingOn) || IsTrain(standingOn->AsPhysical()->m_pAttachedTo)) {
            const auto& trainSpeed = standingOn->AsPhysical()->m_vecMoveSpeed;
            const auto  speed      = trainSpeed.Magnitude();
            const auto  mult       = std::max(0.0f, speed - 0.01f) / std::max(0.01f, speed);
            m_avecTargetHistoryPos[0] += trainSpeed * mult * CTimer::GetTimeStep();
            m_avecTargetHistoryPos[1] += standingOn->AsPhysical()->m_vecMoveSpeed * mult * CTimer::GetTimeStep();
        }
    }

    // 0x523426
    m_vecFront = targetPos - m_avecTargetHistoryPos[0];
    m_vecFront.Normalise();

    {
        const auto histDist = (targetPos - m_avecTargetHistoryPos[1]).Magnitude();
        if (histDist < dist && dist > cfg.MinDistance) {
            dist = std::max(histDist, minDist);
        }
    }

    float beta = std::atan2(-m_vecFront.x, m_vecFront.y) - HALF_PI; // [esp+0x20]
    if (beta < -PI) {
        beta += TWO_PI;
    }

    float targetBeta = ped->GetHeading() - HALF_PI; // [esp+0x34]
    if (targetBeta - beta > PI) {
        targetBeta -= TWO_PI;
    } else if (targetBeta - beta < -PI) {
        targetBeta += TWO_PI;
    }

    if (pad->GetForceCameraBehindPlayer()) {
        s_PedCamForceBehind = true;
    } else if (s_PedCamForceBehind) {
        if (ped->m_vecMoveSpeed.SquaredMagnitude() > 0.001f
            || std::abs(targetBeta - beta) < 0.01f
            || pad->AimWeaponLeftRight(ped)
            || pad->AimWeaponUpDown(ped)
        ) {
            s_PedCamForceBehind = false;
        }
    }

    // Turn towards the ped's heading
    float betaChange = 0.0f;
    float rotSpeed   = 0.0f; // [esp+0x14]
    float maxRot     = 0.0f; // [esp+0x10]
    {
        const auto headingDiff = targetBeta - beta;
        if (std::abs(headingDiff) < 2.96706f || s_PedCamForceBehind || turnSpeedMult != 0.0f) {
            rotSpeed = CTimer::GetTimeStep() * cfg.BetaRotationSpeed;
            maxRot   = CTimer::GetTimeStep() * cfg.BetaMaxRotation;
            if (!s_PedCamForceBehind && turnSpeedMult == 0.0f) {
                const auto speed = ped->m_standingOnEntity
                    ? (ped->m_vecMoveSpeed - ped->m_standingOnEntity->AsPhysical()->m_vecMoveSpeed).Magnitude()
                    : ped->m_vecMoveSpeed.Magnitude();
                rotSpeed = std::min(speed * rotSpeed, 1.0f);
            } else {
                rotSpeed = std::min(rotSpeed * 0.5f, 1.0f);
                maxRot  *= 2.0f;
                if (turnSpeedMult != 0.0f) {
                    rotSpeed *= turnSpeedMult;
                    maxRot   *= turnSpeedMult;
                }
            }
            betaChange = std::clamp(headingDiff * rotSpeed, -maxRot, maxRot);
        }
    }
    beta += betaChange;
    if (m_fHorizontalAngle + PI < beta) {
        beta -= TWO_PI;
    } else if (m_fHorizontalAngle - PI > beta) {
        beta += TWO_PI;
    }
    const auto betaSpeed = (beta - m_fHorizontalAngle) / std::max(CTimer::GetTimeStep(), 1.0f); // [esp+0x58]

    float alpha = std::asin(std::clamp(m_vecFront.z, -1.0f, 1.0f)); // [esp+0x18]

    // Running towards the camera: keep the camera from looking too steeply
    if (const auto absDiff = std::abs(targetBeta - beta); absDiff > HALF_PI && ped->m_vecMoveSpeed.SquaredMagnitude() > 0.002f) {
        const auto f     = std::min((absDiff - HALF_PI) * 1.2f / (PI - HALF_PI), 1.0f);
        const auto limit = HALF_PI - (HALF_PI - DegreesToRadians(20.0f)) * f;
        const auto t     = std::pow(0.9f, CTimer::GetTimeStep());
        if (alpha > limit) {
            alpha = (1.0f - t) * limit + t * alpha;
        } else if (-limit > alpha) {
            alpha = alpha * t - (1.0f - t) * limit;
        }
    }

    // Tilt with the slope/towards swimming or jetpacking angle
    float alphaChange = 0.0f;
    if (extraAlpha != 0.0f || s_PedCamForceBehind && ped->bIsStanding) {
        float targetAlpha;
        if (ped->GetIntelligence()->GetTaskJetPack()) {
            targetAlpha = -DegreesToRadians(20.0f);
        } else if (ped->GetIntelligence()->GetTaskSwim()) {
            targetAlpha = -DegreesToRadians(15.0f);
        } else if (ped->bIsStanding) {
            targetAlpha = -std::asin(std::clamp(DotProduct(ped->field_578, ped->GetForward()), -1.0f, 1.0f));
        } else {
            targetAlpha = 0.0f;
        }
        auto rate = std::min(1.0f * rotSpeed, 1.0f);
        maxRot   *= 4.0f;
        if (extraAlpha != 0.0f) {
            rate   *= extraAlpha;
            maxRot *= extraAlpha;
        }
        alphaChange = std::clamp((targetAlpha - alpha) * rate, -maxRot, maxRot);
    }
    alpha = alpha + alphaChange - baseAlpha;
    if (alpha > cfg.MaxAlphaUp) {
        alpha = cfg.MaxAlphaUp;
    } else if (alpha < -cfg.MaxAlphaDown) {
        alpha = -cfg.MaxAlphaDown;
    }

    const auto alphaMaxSpeed = CTimer::GetTimeStep() * cfg.AlphaMaxSpeed;
    auto       alphaSpeed    = std::clamp((1.0f - std::pow(cfg.AlphaSmoothing, CTimer::GetTimeStep())) * (alpha - m_fVerticalAngle), -alphaMaxSpeed, alphaMaxSpeed); // [esp+0x3c]

    // Player input
    auto aimLR = (float)-pad->AimWeaponLeftRight(ped); // [esp+0x30]
    auto aimUD = (float)pad->AimWeaponUpDown(ped);     // [esp+0x24]
    if (const auto useGun = ped->GetIntelligence()->GetTaskUseGun()) {
        if ((useGun->m_LastCmd == eGunCommand::FIRE || useGun->m_LastCmd == eGunCommand::FIREBURST) && useGun->m_WeaponInfo && !useGun->m_WeaponInfo->flags.bAimWithArm) {
            if (std::abs(aimLR) < std::abs((float)pad->GetPedWalkLeftRight())) {
                aimLR = (float)-pad->GetPedWalkLeftRight();
            }
        }
    }

    // Look where the camera looks when turning it while standing still
    if ((aimUD != 0.0f || aimLR != 0.0f) && !pad->GetPedWalkLeftRight() && !pad->GetPedWalkUpDown()) {
        const auto player   = FindPlayerPed(0);
        const auto plyrFwd  = player->GetForward();
        const auto camFwd   = TheCamera.GetForward();
        if (DotProduct(camFwd, plyrFwd) > 0.3f) {
            auto lookAt = player->GetPosition() + camFwd * 5.0f;
            g_ikChainMan.LookAt("FollowPedSA", player, nullptr, 1500, BONE_UNKNOWN, &lookAt, false, 0.25f, 500, 3, false);
        }
    }

    // Aim input is scaled by the FOV
    const auto fovMult = m_fFOV * 0.0125f; // FOV / 80
    aimLR = std::abs(aimLR) * (fovMult * 0.0714286f) * 0.007f * 0.007f * aimLR;
    aimUD = std::abs(aimUD) * (fovMult * 0.0428571f) * 0.007f * 0.007f * aimUD;

    // Some tasks control the camera
    if (const auto climb = ped->GetIntelligence()->GetTaskClimb()) {
        climb->GetCameraStickModifier(ped, m_fVerticalAngle, m_fHorizontalAngle, aimUD, aimLR);
    } else if (const auto task = ped->GetTaskManager().GetActiveTask(); task->GetTaskType() == TASK_COMPLEX_ENTER_CAR_AS_DRIVER) {
        plugin::CallMethod<0x63A380, CTask*, CPed*, float, float*, float*, float*, float*>(ped->GetTaskManager().GetActiveTask(), ped, dist, &m_fVerticalAngle, &m_fHorizontalAngle, &aimUD, &aimLR);
    }

    // Horizontal
    const auto smoothing   = std::pow(cfg.StickSmoothing, CTimer::GetTimeStep()); // [esp+0x14]
    const auto maxStickSpd = cfg.StickMaxSpeed;                                    // [esp+0x10]
    {
        const auto target = std::clamp(aimLR + betaSpeed, -maxStickSpd, maxStickSpd);
        m_fBetaSpeed      = smoothing * m_fBetaSpeed + (1.0f - smoothing) * target;
        if (std::abs(m_fBetaSpeed) < 0.0001f) {
            m_fBetaSpeed = 0.0f;
        }
    }
    float betaDelta;
    if (CCamera::m_bUseMouse3rdPerson && !pad->DisablePlayerControls) {
        betaDelta    = CPad::NewMouseControllerState.m_AmountMoved.x * -2.5f * (m_fFOV * 0.0125f) * CCamera::m_fMouseAccelHorzntl;
        m_fBetaSpeed = 0.0f;
        aimLR        = betaDelta;
    } else {
        betaDelta = CTimer::GetTimeStep() * m_fBetaSpeed;
    }
    m_fHorizontalAngle += betaDelta;
    ClipBeta();

    // Vertical
    m_fAlphaSpeed = std::clamp((1.0f - smoothing) * m_fAlphaSpeed + aimUD * smoothing, -maxStickSpd, maxStickSpd); // NOTE: R* swapped the smoothing factors here
    if (std::abs(m_fAlphaSpeed) < 0.0001f) {
        m_fAlphaSpeed = 0.0f;
    }
    alpha += CTimer::GetTimeStep() * m_fAlphaSpeed;

    float alphaDelta;
    if (CCamera::m_bUseMouse3rdPerson && !pad->DisablePlayerControls) {
        alphaDelta = CPad::NewMouseControllerState.m_AmountMoved.y * 2.5f * (m_fFOV * 0.0125f) * CCamera::m_fMouseAccelHorzntl;
        if (TheCamera.m_bFading && TheCamera.GetFadingDirection() == 1 && CDraw::FadeValue > 45 || CDraw::FadeValue > 200) {
            // Fading: return to the default angle
            const auto target = -baseAlpha;
            if (target - 0.05f > m_fVerticalAngle) {
                alphaDelta = 0.05f;
            } else if (m_fVerticalAngle < target) {
                alphaDelta = target - m_fVerticalAngle;
            } else if (target + 0.05f < m_fVerticalAngle) {
                alphaDelta = -0.05f;
            } else if (m_fVerticalAngle > target) {
                alphaDelta = target - m_fVerticalAngle;
            } else {
                alphaDelta = 0.0f;
            }
        }
        m_fAlphaSpeed = 0.0f;
    } else {
        alphaDelta = alphaSpeed;
    }
    m_fVerticalAngle += alphaDelta;
    if (m_fVerticalAngle > cfg.MaxAlphaUp) {
        m_fVerticalAngle = cfg.MaxAlphaUp;
        m_fAlphaSpeed    = 0.0f;
    } else if (m_fVerticalAngle < -cfg.MaxAlphaDown) {
        m_fVerticalAngle = -cfg.MaxAlphaDown;
        m_fAlphaSpeed    = 0.0f;
    }

    // Don't let tiny changes through
    static auto& s_LastAlpha = StaticRef<float>(0x8CCE74); // -9999.0f
    static auto& s_LastBeta  = StaticRef<float>(0x8CCE6C); // -9999.0f
    if (std::abs(s_LastAlpha - m_fVerticalAngle) < 0.0001f) {
        m_fVerticalAngle = s_LastAlpha;
    }
    s_LastAlpha = m_fVerticalAngle;
    if (std::abs(s_LastBeta - m_fHorizontalAngle) < 0.0001f) {
        m_fHorizontalAngle = s_LastBeta;
    }
    s_LastBeta = m_fHorizontalAngle;

    m_vecFront = CVector{
        -(std::cos(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
        -(std::sin(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
        std::sin(m_fVerticalAngle)
    };
    GetVectorsReadyForRW();
    TheCamera.m_bCamDirectlyBehind  = false;
    TheCamera.m_bCamDirectlyInFront = false;

    m_vecSource = targetPos - m_vecFront * dist;
    RoundToDecimals(m_vecSource, 4);

    // Update the history with the wanted (not the actual) angles
    {
        alpha += baseAlpha;
        const auto cosAlpha = std::cos(alpha);
        const CVector front{
            -(std::cos(m_fHorizontalAngle) * cosAlpha),
            -(std::sin(m_fHorizontalAngle) * cosAlpha),
            std::sin(alpha)
        };
        m_avecTargetHistoryPos[0] = targetPos - front * closeDist;
        m_avecTargetHistoryPos[1] = targetPos - front * dist;
    }

    // Turn the player with the camera when forced behind
    if (pad->GetForceCameraBehindPlayer() && pad->AimWeaponLeftRight(nullptr)) {
        auto diff = m_fHorizontalAngle - (ped->m_fCurrentRotation - HALF_PI);
        if (diff > PI) {
            diff -= TWO_PI;
        } else if (diff < -PI) {
            diff += TWO_PI;
        }
        if (CTimer::GetTimeStep() * 0.1f > std::abs(diff)) {
            ped->m_fAimingRotation = m_fHorizontalAngle + HALF_PI;
        }
    }

    TheCamera.HandleCameraMotionForDucking(ped, &m_vecSource, &targetPos, false);
    m_vecTargetCoorsForFudgeInter = targetPos;
    RoundToDecimals(m_vecSource, 4);

    CCamera::SetColVarsPed((ePedType)(isInterior ? 1 : 0), TheCamera.m_nPedZoom); // NOTE: R* passes `isInterior` here
    if (gCameraDirection == 3) {
        TheCamera.CameraGenericModeSpecialCases(ped);
        CCollision::bCamCollideWithVehicles = true;
        CCollision::bCamCollideWithObjects  = true;
        CCollision::bCamCollideWithPeds     = true;
        TheCamera.CameraColDetAndReact(&m_vecSource, &targetPos);
        TheCamera.ImproveNearClip(nullptr, ped, &m_vecSource, &targetPos);
        RoundToDecimals(m_vecSource, 4);
    }
    TheCamera.m_bCamDirectlyBehind  = false;
    TheCamera.m_bCamDirectlyInFront = false;
    RoundToDecimals(m_vecSource, 4);
    GetVectorsReadyForRW();

    if (!isInterior
        && TheCamera.m_nWhoIsInControlOfTheCamera != 1
        && ped->bIsStanding
        && !CGameLogic::IsCoopGameGoingOn()
        && !TheCamera.m_bFOVLerpProcessed
        && !TheCamera.m_bVecMoveLinearProcessed
        && !TheCamera.m_bVecTrackLinearProcessed
        && ped->m_vecMoveSpeed.SquaredMagnitude() <= 0.0001f
    ) {
        gIdleCam.Process();
    } else {
        gIdleCam.m_IdleTickerFrames = 0;
    }
    m_bResetStatics = false;
}

// 0x5105C0
void CCam::Process_M16_1stPerson(const CVector&, float, float, float) {
    NOTSA_UNREACHABLE();
}

// 0x511B50
void CCam::Process_Rocket(const CVector& target, float orientation, float speedVar, float speedVarWanted, bool isHeatSeeking) {
    static auto& dword_B6FFF8 = StaticRef<uint32>(0xB6FFF8);
    static auto& dword_B6FFFC = StaticRef<uint32>(0xB6FFFC);
    static auto& byte_B70000  = StaticRef<bool>(0xB70000);

    if (!m_pCamTargetEntity->GetIsTypePed()) {
        return;
    }

    auto* targetPed = m_pCamTargetEntity->AsPed();
    m_fFOV = 70.0f;
    if (m_bResetStatics) {
        if (!CCamera::m_bUseMouse3rdPerson || targetPed->m_pTargetedObject) {
            m_fVerticalAngle = 0.0f;
            m_fHorizontalAngle = targetPed->m_fCurrentRotation - DegreesToRadians(90.0f);
        }
        m_fInitialPlayerOrientation = m_fHorizontalAngle;
        m_bResetStatics             = 0;
        m_bCollisionChecksOn        = true;
        byte_B70000                 = 0;
        dword_B6FFFC                = 0;
        dword_B6FFF8                = 0;
    }
    m_pCamTargetEntity->UpdateRwMatrix();
    m_pCamTargetEntity->UpdateRwFrame();
    CVector headPosition{};
    targetPed->GetTransformedBonePosition(headPosition, eBoneTag::BONE_HEAD, true);
    m_vecSource = headPosition + CVector{0.0f, 0.0f, 0.1f};

    auto*      pad1   = CPad::GetPad(0);
    const auto fov    = m_fFOV / 80.0f;
    const auto amountMouseMoved = pad1->NewMouseControllerState.GetAmountMouseMoved();
    
    if (!amountMouseMoved.IsZero()) {
        m_fHorizontalAngle += -3.0f * amountMouseMoved.x * fov * CCamera::m_fMouseAccelHorzntl;
        m_fVerticalAngle += +4.0f * amountMouseMoved.y * fov * CCamera::m_fMouseAccelVertical;
    } else {
        const auto hv  = (float)-pad1->LookAroundLeftRight(targetPed);
        const auto vv  = (float)pad1->LookAroundUpDown(targetPed);

        m_fHorizontalAngle += sq(hv) / 10000.0f * fov / 17.5f * CTimer::GetTimeStep() * (hv < 0.0f ? -1.0f : 1.0f);
        m_fVerticalAngle   += sq(vv) / 22500.0f * fov / 14.0f * CTimer::GetTimeStep() * (vv < 0.0f ? -1.0f : 1.0f);
    }
    ClipBeta();
    ClipAlpha();

    m_vecFront.Set(
        -(std::cos(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
        -(std::sin(m_fHorizontalAngle) * std::cos(m_fVerticalAngle)),
        std::sin(m_fVerticalAngle)
    );
    GetVectorsReadyForRW();

    const auto heading = CGeneral::GetATanOfXY(m_vecFront.x, m_vecFront.y) - DegreesToRadians(90.0f);
    TheCamera.m_pTargetEntity->AsPed()->m_fCurrentRotation = heading;
    TheCamera.m_pTargetEntity->AsPed()->m_fAimingRotation  = heading;

    if (isHeatSeeking) {
        auto* player     = FindPlayerPed();
        auto* playerData = player->GetPlayerData();
        if (!playerData->m_nFireHSMissilePressedTime) {
            playerData->m_nFireHSMissilePressedTime = CTimer::GetTimeInMS();
        }

        const auto hsTarget = CWeapon::PickTargetForHeatSeekingMissile(
            m_vecSource,
            m_vecFront,
            1.2f,
            player,
            false,
            playerData->m_LastHSMissileTarget
        );

        // NOTE: not sure about the second one
        if (hsTarget && CTimer::GetTimeInMS() - playerData->m_nLastHSMissileLOSTime > 1'000) {
            playerData->m_nLastHSMissileLOSTime = CTimer::GetTimeInMS();

            const auto targetUsesCollision = hsTarget->GetUsesCollision();
            const auto playerUsesCollision = player->GetUsesCollision();
            hsTarget->SetUsesCollision(false);
            player->SetUsesCollision(false);

            const auto isClear = CWorld::GetIsLineOfSightClear(
                player->GetPosition(),
                hsTarget->GetPosition(),
                true,
                true,
                false,
                true,
                false,
                true
            );
            player->SetUsesCollision(playerUsesCollision);
            hsTarget->SetUsesCollision(targetUsesCollision);
            playerData->m_bLastHSMissileLOS = isClear;
        }

        if (!playerData->m_bLastHSMissileLOS || !hsTarget || hsTarget != playerData->m_LastHSMissileTarget) {
            playerData->m_nFireHSMissilePressedTime = CTimer::GetTimeInMS();
        }

        if (hsTarget) {
            CWeaponEffects::MarkTarget(
                CrossHairId(0),
                hsTarget->GetPosition(),
                255,
                255,
                255,
                100,
                1.3f,
                true
            );
        }

        auto& crosshair = gCrossHair[CrossHairId(0)];
        const auto time = CTimer::GetTimeInMS() - playerData->m_nFireHSMissilePressedTime;

        crosshair.m_TimeWhenToDeactivate = 0;
        crosshair.m_Color.Set(
            255,
            time <= 1'500 ? 255 : 0,
            time <= 1'500 ? 255 : 0
        );
        crosshair.m_IsLockedOn            = time <= 1'500 ? 0.0f : 1.0f;
        playerData->m_LastHSMissileTarget = hsTarget;
    }

    constexpr auto ROCKET_CAM_NEARCLIP_PLANE = 0.15f; // 0x8CCC9C
    RwCameraSetNearClipPlane(Scene.m_pRwCamera, ROCKET_CAM_NEARCLIP_PLANE);
}

// 0x517500
void CCam::Process_SpecialFixedForSyphon(const CVector&, float, float, float) {
    NOTSA_UNREACHABLE();
}

// 0x512110
bool CCam::Process_WheelCam(const CVector&, float, float, float) {
    NOTSA_UNREACHABLE();
    return false;
}

// based on 0x51847C - 0x5184EC
void CCam::ApplyUnderwaterMotionBlur() {
    static constexpr uint32 UNDERWATER_CAM_BLUR      = 20;    // 0x8CC7A4
    static constexpr float  UNDERWATER_CAM_MAG_LIMIT = 10.0f; // 0x8CC7A8

    const auto colorMag = std::sqrt(
        sq(CTimeCycle::GetWaterRed()) +
        sq(CTimeCycle::GetWaterGreen()) +
        sq(CTimeCycle::GetWaterBlue())
    );

    const auto factor = (colorMag <= UNDERWATER_CAM_MAG_LIMIT) ? 1.0f : UNDERWATER_CAM_MAG_LIMIT / colorMag;

    TheCamera.SetMotionBlur(
        static_cast<uint32>(factor * CTimeCycle::GetWaterRed()),
        static_cast<uint32>(factor * CTimeCycle::GetWaterGreen()),
        static_cast<uint32>(factor * CTimeCycle::GetWaterBlue()),
        UNDERWATER_CAM_BLUR,
        eMotionBlurType::LIGHT_SCENE
    );
}

// 0x4D58A0
int32 ConvertPedNode2BoneTag(int32 simpleId) {
    const auto map = notsa::make_mapping<int32, int32>({
        { 1,  3 },
        { 2,  5 },
        { 3,  32},
        { 4,  22},
        { 5,  34},
        { 6,  24},
        { 7,  41},
        { 8,  51},
        { 9,  43},
        { 10, 53},
        { 11, 52},
        { 12, 42},
        { 13, 33},
        { 14, 23},
        { 15, 31},
        { 16, 21},
        { 17, 4 },
        { 18, 8 },
    });
    return notsa::find_value_or(map, simpleId, -1);
}

// 0x509A30
bool IsLampPost(eModelID modelId) {
    using namespace ModelIndices;

    return notsa::contains<eModelID>(
        {
            MI_SINGLESTREETLIGHTS1,
            MI_SINGLESTREETLIGHTS2,
            MI_SINGLESTREETLIGHTS3,
            MI_BOLLARDLIGHT,
            MI_MLAMPPOST,
            MI_STREETLAMP1,
            MI_STREETLAMP2,
            MI_TELPOLE02,
            MI_TRAFFICLIGHTS_MIAMI,
            MI_TRAFFICLIGHTS_TWOVERTICAL,
            MI_TRAFFICLIGHTS_3,
            MI_TRAFFICLIGHTS_4,
            MI_TRAFFICLIGHTS_GAY,
            MI_TRAFFICLIGHTS_5,
        },
        modelId
    );
}
