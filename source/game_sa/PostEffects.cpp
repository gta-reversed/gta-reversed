#include "StdInc.h"

#include "PostEffects.h"
#include "CustomBuildingDNPipeline.h"
#include "Clouds.h"

auto& cc_vertices = StaticRef<std::array<RwIm2DVertex, 4>>(0xC400D8);
auto& cc_indices = StaticRef<std::array<RwImVertexIndex, 12>>(0x8D5174); // { 0, 1, 2, 0, 2, 3, 0, 1, 2, 0, 2, 3 };

auto& hpX = StaticRef<std::array<int32, 180>>(0xC3FE08);
auto& hpY = StaticRef<std::array<int32, 180>>(0xC3FB38);
auto& hpS = StaticRef<std::array<int32, 180>>(0xC3F868); // speed

static inline auto& s_DayNightBalanceParamOld = StaticRef<float>(0xC3F860);

static constexpr auto GRAIN_TEXTURE_DIM = 256u; // 256x256

void CPostEffects::InjectHooks() {
    RH_ScopedClass(CPostEffects);
    RH_ScopedCategoryGlobal();

    RH_ScopedInstall(Initialise, 0x704630);
    RH_ScopedInstall(Close, 0x7010C0);
    RH_ScopedInstall(DoScreenModeDependentInitializations, 0x7046D0);
    RH_ScopedInstall(SetupBackBufferVertex, 0x7043D0);
    RH_ScopedInstall(Update, 0x7046A0);
    RH_ScopedInstall(DrawQuad, 0x700EC0);
    RH_ScopedInstall(FilterFX_StoreAndSetDayNightBalance, 0x7034B0);
    RH_ScopedInstall(FilterFX_RestoreDayNightBalance, 0x7034D0);
    RH_ScopedInstall(ImmediateModeFilterStuffInitialize, 0x703CC0);
    RH_ScopedInstall(ImmediateModeRenderStatesSet, 0x700D70);
    RH_ScopedInstall(ImmediateModeRenderStatesStore, 0x700CC0, {.Locked = true}); // EAX is overriden when unhooked for some reason
    RH_ScopedInstall(ImmediateModeRenderStatesReStore, 0x700E00);
    RH_ScopedInstall(ScriptCCTVSwitch, 0x7011B0);
    RH_ScopedInstall(ScriptDarknessFilterSwitch, 0x701170);
    RH_ScopedInstall(ScriptHeatHazeFXSwitch, 0x701160);
    RH_ScopedInstall(ScriptInfraredVisionSwitch, 0x701140);
    RH_ScopedInstall(ScriptNightVisionSwitch, 0x701120);
    RH_ScopedInstall(ScriptResetForEffects, 0x7010F0);
    RH_ScopedInstall(UnderWaterRipple, 0x7039C0);
    RH_ScopedInstall(HeatHazeFXInit, 0x701450);
    RH_ScopedInstall(HeatHazeFX, 0x701780);
    RH_ScopedInstall(IsVisionFXActive, 0x7034F0);
    RH_ScopedInstall(NightVision, 0x7011C0);
    RH_ScopedInstall(NightVisionSetLights, 0x7012E0);
    RH_ScopedInstall(SetFilterMainColour, 0x703520);
    RH_ScopedInstall(InfraredVision, 0x703F80);
    RH_ScopedInstall(InfraredVisionSetLightsForDefaultObjects, 0x701430);
    RH_ScopedInstall(InfraredVisionStoreAndSetLightsForHeatObjects, 0x701320);
    RH_ScopedInstall(InfraredVisionRestoreLightsForHeatObjects, 0x701410);
    RH_ScopedInstall(Fog, 0x704150);
    RH_ScopedInstall(CCTV, 0x702F40);
    RH_ScopedInstall(Grain, 0x7037C0);
    RH_ScopedInstall(SpeedFX, 0x7030A0);
    RH_ScopedInstall(DarknessFilter, 0x702F00);
    RH_ScopedInstall(ColourFilter, 0x703650);
    RH_ScopedInstall(Radiosity, 0x702080);
    RH_ScopedInstall(SetSpeedFXManualSpeedCurrentFrame, 0x700BE0);
    RH_ScopedInstall(Render, 0x7046E0);
}

// 0x704630
void CPostEffects::Initialise() {
    SetupBackBufferVertex();
    if (m_GrainRaster = RwRasterCreate(GRAIN_TEXTURE_DIM, GRAIN_TEXTURE_DIM, 32, rwRASTERFORMAT8888 | rwRASTERTYPETEXTURE)) {
        auto* pixels = RwRasterLock(m_GrainRaster, 0, rwRASTERLOCKWRITE);
        for (auto i = 0u; i < sq(GRAIN_TEXTURE_DIM); i += 4) {
            pixels[i + 0] = pixels[i + 1] = pixels[i + 2] = pixels[i + 3] = static_cast<uint8>(CGeneral::GetRandomNumber());
        }

        RwRasterUnlock(m_GrainRaster);
    }
}

// 0x7010C0
void CPostEffects::Close() {
    RwRasterDestroy(m_GrainRaster);
    if (m_RasterFrontBuffer) {
        RwRasterDestroy(std::exchange(m_RasterFrontBuffer, nullptr));
    }
}

// 0x7046D0
void CPostEffects::DoScreenModeDependentInitializations() {
    ImmediateModeFilterStuffInitialize();
    HeatHazeFXInit();
}

// 0x7043D0
void CPostEffects::SetupBackBufferVertex() {
    RwRaster* raster = RwCameraGetRaster(Scene.m_pRwCamera);

    // clamp width/height to next (or equal) 2^n
    const auto width   = std::bit_ceil(static_cast<uint32>(RwRasterGetWidth(raster)));
    const auto height  = std::bit_ceil(static_cast<uint32>(RwRasterGetHeight(raster)));
    const auto fwidth  = float(width);
    const auto fheight = float(height);

    if (m_RasterFrontBuffer && (width != RwRasterGetWidth(m_RasterFrontBuffer) || height != RwRasterGetHeight(m_RasterFrontBuffer))) {
        RwRasterDestroy(std::exchange(m_RasterFrontBuffer, nullptr));
    }
    if (!m_RasterFrontBuffer) {
        m_RasterFrontBuffer = RasterCreatePostEffects(RwRect{ .w = (int32)width, .h = (int32)height });

        if (!m_RasterFrontBuffer) {
            NOTSA_LOG_ERR("Error subrastering");
        }
    }

    cc_vertices[0].x   = 0.0f;
    cc_vertices[0].y   = 0.0f;
    cc_vertices[0].z   = RwIm2DGetNearScreenZ();
    cc_vertices[0].rhw = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    cc_vertices[0].u   = 0.5f / fwidth;
    cc_vertices[0].v   = 0.5f / fheight;

    cc_vertices[1].x   = 0.0f;
    cc_vertices[1].y   = fheight;
    cc_vertices[1].z   = RwIm2DGetNearScreenZ();
    cc_vertices[1].rhw = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    cc_vertices[1].u   = 0.5f / fwidth;
    cc_vertices[1].v   = (fheight + 0.5f) / fheight;

    cc_vertices[2].x   = fwidth;
    cc_vertices[2].y   = fheight;
    cc_vertices[2].z   = RwIm2DGetNearScreenZ();
    cc_vertices[2].rhw = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    cc_vertices[2].u   = (fwidth + 0.5f) / fwidth;
    cc_vertices[2].v   = (fheight + 0.5f) / fheight;

    cc_vertices[3].x   = fwidth;
    cc_vertices[3].y   = 0.0f;
    cc_vertices[3].z   = RwIm2DGetNearScreenZ();
    cc_vertices[3].rhw = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    cc_vertices[3].u   = (fwidth + 0.5f) / fwidth;
    cc_vertices[3].v   = 0.5f / fheight;

    if (m_RasterFrontBuffer) {
        DoScreenModeDependentInitializations();
    }
}

// 0x7046A0
void CPostEffects::Update() {
    ZoneScoped;

    m_RainEnable = CWeather::Rain > 0.0f;
    if (!m_RasterFrontBuffer) {
        SetupBackBufferVertex();
    }
}

// 0x700EC0
void CPostEffects::DrawQuad(float x1, float y1, float x2, float y2, uint8 red, uint8 green, uint8 blue, uint8 alpha, RwRaster* raster) {
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

    const auto color = CRGBA(red, green, blue, alpha).ToIntARGB();

    ms_imf.quad[0].x = x1;
    ms_imf.quad[0].y = y1;
    ms_imf.quad[0].z = ms_imf.screenZ;
    ms_imf.quad[0].emissiveColor = color;

    ms_imf.quad[1].x = x1 + x2;
    ms_imf.quad[1].y = y1;
    ms_imf.quad[1].z = ms_imf.screenZ;
    ms_imf.quad[1].emissiveColor = color;

    ms_imf.quad[2].x = x1;
    ms_imf.quad[2].y = y1 + y2;
    ms_imf.quad[2].z = ms_imf.screenZ;
    ms_imf.quad[2].emissiveColor = color;

    ms_imf.quad[3].x = x1 + x2;
    ms_imf.quad[3].y = y1 + y2;
    ms_imf.quad[3].z = ms_imf.screenZ;
    ms_imf.quad[3].emissiveColor = color;

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, ms_imf.quad.data(), 4);
}

// 0x701060
void CPostEffects::DrawQuadSetDefaultUVs() {
    DrawQuadSetUVs(0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
}

// 0x700F90
void CPostEffects::DrawQuadSetUVs(float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4) {
    ms_imf.quad[0].u = u1;
    ms_imf.quad[0].v = v1;
    ms_imf.quad[1].u = u2;
    ms_imf.quad[1].v = v2;
    ms_imf.quad[2].u = u3;
    ms_imf.quad[2].v = v3;
    ms_imf.quad[3].u = u4;
    ms_imf.quad[3].v = v4;
}

// 0x700FE0
void CPostEffects::DrawQuadSetPixelUVs(float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2) {
    const float x = 1.0f / ms_imf.sizeDrawBufferX;
    const float y = 1.0f / ms_imf.sizeDrawBufferY;

    ms_imf.quad[0].u = x * u0;
    ms_imf.quad[0].v = y * v0;

    ms_imf.quad[1].u = x * u1;
    ms_imf.quad[1].v = y * v1;

    ms_imf.quad[2].u = x * u2;
    ms_imf.quad[2].v = y * v2;

    ms_imf.quad[3].u = x * u3;
    ms_imf.quad[3].v = y * v3;
}

// 0x7034B0
void CPostEffects::FilterFX_StoreAndSetDayNightBalance() {
    if (!m_bInCutscene) {
        s_DayNightBalanceParamOld = CCustomBuildingDNPipeline::m_fDNBalanceParam;
        CCustomBuildingDNPipeline::m_fDNBalanceParam = m_VisionFXDayNightBalance;
    }
}

// 0x7034D0
void CPostEffects::FilterFX_RestoreDayNightBalance() {
    if (!m_bInCutscene) {
        CCustomBuildingDNPipeline::m_fDNBalanceParam = s_DayNightBalanceParamOld;
    }
}

// 0x703CC0
void CPostEffects::ImmediateModeFilterStuffInitialize() {
    ms_imf.screenZ          = RwIm2DGetNearScreenZ();
    ms_imf.RasterDrawBuffer = m_RasterFrontBuffer;
    ms_imf.uMinTri          = 0.0f;
    ms_imf.vMinTri          = 0.0f;
    ms_imf.uMaxTri          = 2.0f;
    ms_imf.vMaxTri          = 2.0f;
    ms_imf.recipCameraZ     = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    ms_imf.sizeDrawBufferX  = RwRasterGetWidth(ms_imf.RasterDrawBuffer);
    ms_imf.sizeDrawBufferY  = RwRasterGetHeight(ms_imf.RasterDrawBuffer);

    ms_imf.triangle[0] = {
        .x   = 0.0f,
        .y   = 0.0f,
        .z   = ms_imf.screenZ,
        .rhw = ms_imf.recipCameraZ,
        .u   = 0.0f,
        .v   = 0.0f
    };
    ms_imf.triangle[1] = {
        .x   = 2.0f * (float)ms_imf.sizeDrawBufferX,
        .y   = 0.0f,
        .z   = ms_imf.screenZ,
        .rhw = ms_imf.recipCameraZ,
        .u   = 2.0f,
        .v   = 0.0f
    };
    ms_imf.triangle[2] = {
        .x   = 0.0f,
        .y   = 2.0f * (float)ms_imf.sizeDrawBufferY,
        .z   = ms_imf.screenZ,
        .rhw = ms_imf.recipCameraZ,
        .u   = 0.0f,
        .v   = 2.0f
    };

    constexpr auto DEFAULT_QUAD_COLOR = 0xFF00C800;

    ms_imf.quad[0] = {
        .x             = 0.0f,
        .y             = 0.0f,
        .z             = ms_imf.screenZ,
        .rhw           = ms_imf.recipCameraZ,
        .emissiveColor = DEFAULT_QUAD_COLOR,
        .u             = 0.0f,
        .v             = 0.0f
    };
    ms_imf.quad[1] = {
        .x             = 0.0f,
        .y             = 0.0f,
        .z             = ms_imf.screenZ,
        .rhw           = ms_imf.recipCameraZ,
        .emissiveColor = DEFAULT_QUAD_COLOR,
        .u             = 1.0f,
        .v             = 0.0f
    };
    ms_imf.quad[2] = {
        .x             = 0.0f,
        .y             = 0.0f,
        .z             = ms_imf.screenZ,
        .rhw           = ms_imf.recipCameraZ,
        .emissiveColor = DEFAULT_QUAD_COLOR,
        .u             = 0.0f,
        .v             = 1.0f
    };
    ms_imf.quad[3] = {
        .x             = 0.0f,
        .y             = 0.0f,
        .z             = ms_imf.screenZ,
        .rhw           = ms_imf.recipCameraZ,
        .emissiveColor = DEFAULT_QUAD_COLOR,
        .u             = 1.0f,
        .v             = 1.0f
    };

    const auto* frameBuffer = RwCameraGetRaster(Scene.m_pRwCamera);
    ms_imf.fFrontBufferU1 = ms_imf.fFrontBufferV1 = 0.0f;
    ms_imf.fFrontBufferU2 = SCREEN_WIDTH / std::bit_ceil(static_cast<uint32>(RwRasterGetWidth(frameBuffer)));
    ms_imf.fFrontBufferV2 = SCREEN_HEIGHT / std::bit_ceil(static_cast<uint32>(RwRasterGetHeight(frameBuffer)));
}

// 0x700D70
void CPostEffects::ImmediateModeRenderStatesSet() {
    RwRenderStateSet(rwRENDERSTATESRCBLEND,          RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,         RWRSTATE(rwBLENDINVSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATECULLMODE,          RWRSTATE(rwCULLMODECULLNONE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATESHADEMODE,         RWRSTATE(rwSHADEMODEGOURAUD));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,    RWRSTATE(rwTEXTUREADDRESSCLAMP));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     RWRSTATE(rwFILTERNEAREST));
}

// 0x700CC0
void CPostEffects::ImmediateModeRenderStatesStore() {
    RwRenderStateGet(rwRENDERSTATESRCBLEND,          &ms_imf.blendSrc);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND,         &ms_imf.blendDst);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE,         &ms_imf.bFog);
    RwRenderStateGet(rwRENDERSTATECULLMODE,          &ms_imf.cullMode);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE,       &ms_imf.bZTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE,      &ms_imf.bZWrite);
    RwRenderStateGet(rwRENDERSTATESHADEMODE,         &ms_imf.shadeMode);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &ms_imf.bVertexAlpha);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS,    &ms_imf.textureAddress);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER,     &ms_imf.textureFilter);
}

// 0x700E00
void CPostEffects::ImmediateModeRenderStatesReStore() {
    RwRenderStateSet(rwRENDERSTATESRCBLEND,           RWRSTATE(ms_imf.blendSrc));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,          RWRSTATE(ms_imf.blendDst));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,          RWRSTATE(ms_imf.bFog));
    RwRenderStateSet(rwRENDERSTATECULLMODE,           RWRSTATE(ms_imf.cullMode));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,        RWRSTATE(ms_imf.bZTest));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,       RWRSTATE(ms_imf.bZWrite));
    RwRenderStateSet(rwRENDERSTATESHADEMODE,          RWRSTATE(ms_imf.shadeMode));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,  RWRSTATE(ms_imf.bVertexAlpha));
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,     RWRSTATE(ms_imf.textureAddress));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,      RWRSTATE(ms_imf.textureFilter));
}

// 0x700C90
RwRaster* CPostEffects::RasterCreatePostEffects(RwRect rect) {
    return RwRasterCreate(rect.w, rect.h, RwRasterGetDepth(RwCameraGetRaster(Scene.m_pRwCamera)), rwRASTERTYPEZBUFFER | rwRASTERTYPETEXTURE);
}

// 0x7011B0
void CPostEffects::ScriptCCTVSwitch(bool enable) {
    m_bCCTV = enable;
}

// 0x701170
void CPostEffects::ScriptDarknessFilterSwitch(bool enable, int32 alpha) {
    m_bDarknessFilter = enable;
    m_DarknessFilterAlpha = alpha == -1
        ? m_DarknessFilterAlphaDefault
        : std::clamp(alpha, 0, 255);
}

// 0x701160
void CPostEffects::ScriptHeatHazeFXSwitch(bool enable) {
    m_bHeatHazeFX = enable;
}

// 0x701140
void CPostEffects::ScriptInfraredVisionSwitch(bool enable) {
    if (enable) {
        m_bInfraredVision = true;
        m_bNightVision = false;
    } else {
        m_bInfraredVision = false;
    }
}

// 0x701120
void CPostEffects::ScriptNightVisionSwitch(bool enable) {
    if (enable) {
        m_bNightVision = true;
        m_bInfraredVision = false;
    } else {
        m_bNightVision = false;
    }
}

// 0x7010F0
void CPostEffects::ScriptResetForEffects() {
    m_bNightVision = false;
    m_bInfraredVision = false;
    m_bHeatHazeFX = false;
    m_bDarknessFilter = false;
    m_bCCTV = false;
    CWaterLevel::m_bWaterFogScript = true;
}

// 0x7039C0
void CPostEffects::UnderWaterRipple(CRGBA color, float xoffset, float yoffset, float strength, float speed, float freq) {
    color.a = 255;

    RwCameraEndUpdate(Scene.m_pRwCamera);
    RsCameraBeginUpdate(Scene.m_pRwCamera);
    uiTempBufferVerticesStored = uiTempBufferIndicesStored = 0;
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, CPostEffects::m_RasterFrontBuffer);

    const auto rasterWidth   = RwRasterGetWidth(CPostEffects::m_RasterFrontBuffer);
    const auto rasterHeight  = RwRasterGetHeight(CPostEffects::m_RasterFrontBuffer);
    const auto fRasterWidth  = float(rasterWidth);
    const auto fRasterHeight = float(rasterHeight);
    const auto recipNearClip = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);

    const auto EmitVertex = [&](float wave, int32 y) {
        const auto i = uiTempBufferVerticesStored;

        TempBufferVertices.m_2d[i].x             = 0.0f;
        TempBufferVertices.m_2d[i].y             = float(y);
        TempBufferVertices.m_2d[i].z             = RwIm2DGetNearScreenZ();
        TempBufferVertices.m_2d[i].rhw           = recipNearClip;
        TempBufferVertices.m_2d[i].u             = (wave + xoffset) / fRasterWidth;
        TempBufferVertices.m_2d[i].v             = float(y) / fRasterHeight;
        TempBufferVertices.m_2d[i].emissiveColor = color.ToIntABGR();

        TempBufferVertices.m_2d[i + 1].x             = float(int32(2.0f * xoffset) + rasterWidth);
        TempBufferVertices.m_2d[i + 1].y             = float(y);
        TempBufferVertices.m_2d[i + 1].z             = RwIm2DGetNearScreenZ();
        TempBufferVertices.m_2d[i + 1].rhw           = recipNearClip;
        TempBufferVertices.m_2d[i + 1].u             = (fRasterWidth + wave - xoffset) / fRasterWidth;
        TempBufferVertices.m_2d[i + 1].v             = float(y) / fRasterHeight;
        TempBufferVertices.m_2d[i + 1].emissiveColor = color.ToIntABGR();

        uiTempBufferVerticesStored += 2;
    };

    if (rasterHeight > 0) {
        auto y = 0;
        for (; y < rasterHeight; y = int32((float)y + yoffset)) {
            EmitVertex(std::sin(freq * (float)y + speed * (float)CTimer::GetTimeInMS()) * xoffset, y);
        }
        EmitVertex(std::sin(freq * (float)y + speed * (float)CTimer::GetTimeInMS()) * xoffset, y);
    } else {
        // unexpected path?
        EmitVertex(std::sin(speed * (float)CTimer::GetTimeInMS()) * xoffset, 0);
    }

    if (uiTempBufferVerticesStored > 2) {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, TempBufferVertices.m_2d, uiTempBufferVerticesStored);
    }
    ImmediateModeRenderStatesReStore();
}

// unused
// 0x703CB0
void CPostEffects::UnderWaterRippleFadeToFX() {
    // NOP
}

// 0x701450
void CPostEffects::HeatHazeFXInit() {
    // m_HeatHazeFXType always HEAT_HAZE_0
    if (m_HeatHazeFXType == m_HeatHazeFXTypeLast)
        return;

    switch (m_HeatHazeFXType) {
    case HEAT_HAZE_0:
        m_HeatHazeFXIntensity   = 80;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin    = 12;
        m_HeatHazeFXSpeedMax    = 18;
        m_HeatHazeFXScanSizeX   = uint32(SCREEN_STRETCH_X(47.0f));
        m_HeatHazeFXScanSizeY   = uint32(SCREEN_STRETCH_Y(47.0f));
        m_HeatHazeFXRenderSizeX = uint32(SCREEN_STRETCH_X(50.0f));
        m_HeatHazeFXRenderSizeY = uint32(SCREEN_STRETCH_Y(50.0f));
        break;
    case HEAT_HAZE_1:
        m_HeatHazeFXIntensity   = 32;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin    = 6;
        m_HeatHazeFXSpeedMax    = 10;
        m_HeatHazeFXScanSizeX   = uint32(SCREEN_STRETCH_X(100.0f));
        m_HeatHazeFXScanSizeY   = uint32(SCREEN_STRETCH_Y(52.0f));
        m_HeatHazeFXRenderSizeX = uint32(SCREEN_STRETCH_X(100.0f));
        m_HeatHazeFXRenderSizeY = uint32(SCREEN_STRETCH_Y(60.0f));
        break;
    case HEAT_HAZE_2:
        m_HeatHazeFXIntensity   = 32;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin    = 4;
        m_HeatHazeFXSpeedMax    = 8;
        m_HeatHazeFXScanSizeX   = uint32(SCREEN_STRETCH_X(70.0f));
        m_HeatHazeFXScanSizeY   = uint32(SCREEN_STRETCH_Y(70.0f));
        m_HeatHazeFXRenderSizeX = uint32(SCREEN_STRETCH_X(80.0f));
        m_HeatHazeFXRenderSizeY = uint32(SCREEN_STRETCH_Y(80.0f));
        break;
    case HEAT_HAZE_3:
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXIntensity   = 150;
        m_HeatHazeFXSpeedMin    = 5;
        m_HeatHazeFXSpeedMax    = 8;
        m_HeatHazeFXScanSizeX   = uint32(SCREEN_STRETCH_X(60.0f));
        m_HeatHazeFXScanSizeY   = uint32(SCREEN_STRETCH_Y(24.0f));
        m_HeatHazeFXRenderSizeX = uint32(SCREEN_STRETCH_X(62.0f));
        m_HeatHazeFXRenderSizeY = uint32(SCREEN_STRETCH_Y(24.0f));
        break;
    case HEAT_HAZE_4:
        m_HeatHazeFXRandomShift = 1;
        m_HeatHazeFXIntensity   = 150;
        m_HeatHazeFXSpeedMin    = 5;
        m_HeatHazeFXSpeedMax    = 8;
        m_HeatHazeFXScanSizeX   = uint32(SCREEN_STRETCH_X(60.0f));
        m_HeatHazeFXScanSizeY   = uint32(SCREEN_STRETCH_Y(24.0f));
        m_HeatHazeFXRenderSizeX = uint32(SCREEN_STRETCH_X(62.0f));
        m_HeatHazeFXRenderSizeY = uint32(SCREEN_STRETCH_Y(24.0f));
        break;
    default:
        break;
    }

    m_HeatHazeFXTypeLast = m_HeatHazeFXType;

    for (auto i = 0; i < 180; i++) {
        hpX[i] = CGeneral::GetRandomNumberInRange(0, RwRasterGetWidth(m_RasterFrontBuffer) - m_HeatHazeFXScanSizeX);  // 0x7016A0
        hpY[i] = CGeneral::GetRandomNumberInRange(0, RwRasterGetHeight(m_RasterFrontBuffer) - m_HeatHazeFXScanSizeY); // 0x7016E5
        hpS[i] = CGeneral::GetRandomNumberInRange(m_HeatHazeFXSpeedMin,  m_HeatHazeFXSpeedMax);
    }
}

// 0x701780
void CPostEffects::HeatHazeFX(float intensity, bool alphaMaskMode) {
    const auto hasStencil = RwRasterGetDepth(RwCameraGetRaster(Scene.m_pRwCamera)) != 16;

    if (alphaMaskMode) {
        RwRGBA clearColor{ 0, 0, 0, 0 };
        RwCameraClear(Scene.m_pRwCamera, &clearColor, rwCAMERACLEARZ);
        ImmediateModeRenderStatesStore();
        ImmediateModeRenderStatesSet();
        RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDSRCALPHA));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDONE));
        if (hasStencil) {
            RwRenderStateSet(rwRENDERSTATESTENCILENABLE,      RWRSTATE(TRUE));
            RwRenderStateSet(rwRENDERSTATESTENCILFAIL,        RWRSTATE(rwSTENCILOPERATIONKEEP));
            RwRenderStateSet(rwRENDERSTATESTENCILZFAIL,       RWRSTATE(rwSTENCILOPERATIONKEEP));
            RwRenderStateSet(rwRENDERSTATESTENCILPASS,        RWRSTATE(rwSTENCILOPERATIONREPLACE));
            RwRenderStateSet(rwRENDERSTATESTENCILFUNCTIONREF, RWRSTATE(0));
            RwRenderStateSet(rwRENDERSTATESTENCILFUNCTION,    RWRSTATE(rwSTENCILFUNCTIONALWAYS));
        }
        DrawQuad(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 0, 255, nullptr);
        if (hasStencil) {
            RwRenderStateSet(rwRENDERSTATESTENCILFUNCTIONREF, RWRSTATE(1));
        }
        g_fx.Render(TheCamera.m_pRwCamera, true);
        ImmediateModeRenderStatesReStore();
    } else {
        m_HeatHazeFXMaskModeTest = false;
    }

    // 0x7018B1
    const auto clampedIntensity = std::clamp(intensity, 0.0f, 1.0f);
    HeatHazeFXInit();

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, RWRSTATE(rwTEXTUREADDRESSCLAMP));
    RwCameraEndUpdate(Scene.m_pRwCamera);
    RwRasterPushContext(m_RasterFrontBuffer);
    RwRasterRenderFast(RwCameraGetRaster(Scene.m_pRwCamera), 0, 0);
    RwRasterPopContext();
    RsCameraBeginUpdate(Scene.m_pRwCamera);

    uiTempBufferVerticesStored = uiTempBufferIndicesStored = 0;
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(TRUE));

    const auto alpha = (uint8)(int32)((float)m_HeatHazeFXIntensity * clampedIntensity);

    // NOTE: The stencil test is only enabled in the alpha mask mode, so without it these do nothing (same in the original)
    if (hasStencil) {
        RwRenderStateSet(rwRENDERSTATESTENCILPASS,        RWRSTATE(rwSTENCILOPERATIONKEEP));
        RwRenderStateSet(rwRENDERSTATESTENCILFUNCTIONREF, RWRSTATE(1));
        RwRenderStateSet(rwRENDERSTATESTENCILFUNCTION,    RWRSTATE(rwSTENCILFUNCTIONEQUAL));
    }
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,   RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,  RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RWRSTATE(m_RasterFrontBuffer));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(rwFILTERLINEAR));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,      RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,     RWRSTATE(rwBLENDINVSRCALPHA));

    const auto recipNearClip = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    const auto rasterWidth   = RwRasterGetWidth(m_RasterFrontBuffer);
    const auto rasterHeight  = RwRasterGetHeight(m_RasterFrontBuffer);

    const auto PushQuad      = [](const auto& SetVertex) {
        auto* const vertices = &aRadiosityVertexBuffer[uiTempBufferVerticesStored];
        SetVertex(&vertices[0], 0, 0);
        SetVertex(&vertices[1], 1, 0);
        SetVertex(&vertices[2], 0, 1);
        SetVertex(&vertices[3], 1, 1);
        RenderBuffer::PushIndices({ 0, 2, 1, 1, 2, 3 }, true);
        uiTempBufferVerticesStored += 4;
    };

    if (!m_HeatHazeFXMaskModeTest) {
        // 0x7019FD
        const auto color   = CRGBA(255, 255, 255, alpha).ToIntARGB();
        const auto offsetX = (m_HeatHazeFXRenderSizeX - m_HeatHazeFXScanSizeX) / 2;
        const auto offsetY = (m_HeatHazeFXRenderSizeY - m_HeatHazeFXScanSizeY) / 2;

        for (auto i = 0u; i < hpX.size(); i++) {
            auto scanX = hpX[i];
            auto scanY = hpY[i];
            auto x     = scanX - offsetX;
            auto y     = scanY - offsetY;
            if (m_HeatHazeFXRandomShift > 0) {
                x += CGeneral::GetRandomNumberInRange(-m_HeatHazeFXRandomShift, m_HeatHazeFXRandomShift);
                y += CGeneral::GetRandomNumberInRange(-m_HeatHazeFXRandomShift, m_HeatHazeFXRandomShift);
            }

            // 0x701B33
            if (x < 0) {
                scanX += offsetX;
                x = 0;
            }
            if (x > rasterWidth - m_HeatHazeFXRenderSizeX) {
                x = rasterWidth - m_HeatHazeFXRenderSizeX;
                scanX -= offsetX;
            }
            if (y < 0) {
                scanY += offsetY;
                y = 0;
            }
            if (y > rasterHeight - m_HeatHazeFXRenderSizeY) {
                y = rasterHeight - m_HeatHazeFXRenderSizeY;
                scanY -= offsetY;
            }

            // 0x701BA7
            PushQuad([&](RwD3D9Vertex* vtx, int32 right, int32 bottom) {
                RwIm2DVertexSetScreenX(vtx, (float)(x + right * m_HeatHazeFXRenderSizeX));
                RwIm2DVertexSetScreenY(vtx, (float)(y + bottom * m_HeatHazeFXRenderSizeY));
                RwIm2DVertexSetScreenZ(vtx, RwIm2DGetNearScreenZ());
                RwIm2DVertexSetRecipCameraZ(vtx, recipNearClip);
                RwIm2DVertexSetU(vtx, (float)(scanX + right * m_HeatHazeFXScanSizeX) / (float)rasterWidth, recipNearClip);
                RwIm2DVertexSetV(vtx, (float)(scanY + bottom * m_HeatHazeFXScanSizeY) / (float)rasterHeight, recipNearClip);
                vtx->emissiveColor = color;
            });

            // 0x701D61
            hpY[i] -= (int32)(CTimer::GetTimeStep() * 0.5f * (float)hpS[i]);
            if (hpY[i] < 0) {
                hpX[i] = CGeneral::GetRandomNumberInRange(0, rasterWidth - m_HeatHazeFXScanSizeX);
                hpY[i] = rasterHeight - m_HeatHazeFXScanSizeY;
                hpS[i] = CGeneral::GetRandomNumberInRange(m_HeatHazeFXSpeedMin, m_HeatHazeFXSpeedMax);
            }
        }
    } else {
        // 0x701E84 - one red quad over the whole buffer, no UVs set (same in the original)
        const auto color = CRGBA(255, 0, 0, alpha).ToIntARGB();
        PushQuad([&](RwD3D9Vertex* vtx, int32 right, int32 bottom) {
            RwIm2DVertexSetScreenX(vtx, (float)(right * rasterWidth));
            RwIm2DVertexSetScreenY(vtx, (float)(bottom * rasterHeight));
            RwIm2DVertexSetScreenZ(vtx, RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(vtx, recipNearClip); // NOTSA/BUGFIX: The original writes the rhw of the 3rd and 4th vertex into the 1st and 2nd (0x701F1D, 0x701F55)
            vtx->emissiveColor = color;
        });
    }

    // 0x701FBF
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RWRSTATE(m_RasterFrontBuffer));
    if (uiTempBufferVerticesStored) {
        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, aRadiosityVertexBuffer, uiTempBufferVerticesStored, aTempBufferIndices, uiTempBufferIndicesStored);
    }
    uiTempBufferVerticesStored = 0;

    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RWRSTATE(nullptr));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,          RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,         RWRSTATE(rwBLENDINVSRCALPHA));
    if (hasStencil) {
        RwRenderStateSet(rwRENDERSTATESTENCILENABLE, RWRSTATE(FALSE));
    }
}

// 0x7034F0
bool CPostEffects::IsVisionFXActive() {
    return !m_bInCutscene && (m_bNightVision || m_bInfraredVision);
}

// 0x7011C0
void CPostEffects::NightVision() {
    if (m_NightVisionSwitchOnFXCount > 0.0f) {
        m_NightVisionSwitchOnFXCount = notsa::step_down_to(m_NightVisionSwitchOnFXCount, 0.0f, CTimer::GetTimeStep()); // 0x7011E4

        ImmediateModeRenderStatesStore();
        ImmediateModeRenderStatesSet();
        RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDONE));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDONE));

        for (auto i = 0, end = (int32)m_NightVisionSwitchOnFXCount; i < end; i++) {
            DrawQuad(0.0f, 0.0f, (float)ms_imf.sizeDrawBufferX, (float)ms_imf.sizeDrawBufferY, 8, 8, 8, 255, ms_imf.RasterDrawBuffer);
        }

        ImmediateModeRenderStatesReStore();
    }

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDZERO));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDSRCCOLOR));
    DrawQuad(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 32, 255, 32, 255, nullptr);
    ImmediateModeRenderStatesReStore();
}

// 0x7012E0
void CPostEffects::NightVisionSetLights() {
    if (m_bNightVision && !m_bInCutscene) {
        SetLightsForNightVision();
    }
}

// 0x703520
void CPostEffects::SetFilterMainColour(RwRaster* raster, RwRGBA color) {
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     RWRSTATE(rwFILTERNEAREST));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RWRSTATE(m_RasterFrontBuffer));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(TRUE));

    RwIm2DVertexSetRealRGBA(&cc_vertices[0], color.red, color.green, color.blue, color.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[1], color.red, color.green, color.blue, color.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[2], color.red, color.green, color.blue, color.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[3], color.red, color.green, color.blue, color.alpha);

    RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDDESTALPHA));
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, cc_vertices.data(), std::size(cc_vertices), cc_indices.data(), std::size(cc_indices) / 2); // size 4 and 6

    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RWRSTATE(NULL));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,          RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,         RWRSTATE(rwBLENDINVSRCALPHA));
}

// 0x703F80
void CPostEffects::InfraredVision(RwRGBA color, RwRGBA colorMain) {
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();

    RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDONE));

    float radius = m_fInfraredVisionFilterRadius * 100.0f;
    int32 i = 0, j = 0; // todo: use for loop?
    float xy;
    do {
        j = i + 1;
        DrawQuadSetUVs(
            ms_imf.fFrontBufferU1, ms_imf.fFrontBufferV1,
            ms_imf.fFrontBufferU2, ms_imf.fFrontBufferV1,
            ms_imf.fFrontBufferU1, ms_imf.fFrontBufferV2,
            ms_imf.fFrontBufferU2, ms_imf.fFrontBufferV2
        );

        xy = (float)(j) * radius;
        DrawQuad(
            -xy,
            -xy,
            SCREEN_WIDTH + xy + xy,
            SCREEN_HEIGHT + xy + xy,
            color.red,
            color.green,
            color.blue,
            255,
            ms_imf.RasterDrawBuffer
        );
        i = j;
    } while (j < 4);

    DrawQuadSetDefaultUVs();

    RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDZERO));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDSRCCOLOR));

    DrawQuad(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 255, 64, 255, 255, nullptr);
    ImmediateModeRenderStatesReStore();
    SetFilterMainColour(ms_imf.RasterDrawBuffer, colorMain);
}

// 0x701430
void CPostEffects::InfraredVisionSetLightsForDefaultObjects() {
    if (m_bInfraredVision && !m_bInCutscene) {
        SetLightsForInfraredVisionDefaultObjects();
    }
}

// unused
// 0x701300
void CPostEffects::InfraredVisionSetLightsForHeatObjects() {
    if (m_bInfraredVision && !m_bInCutscene) {
        SetLightsForInfraredVisionHeatObjects();
    }
}

// 0x701320
void CPostEffects::InfraredVisionStoreAndSetLightsForHeatObjects(CPed* ped) {
    if (!m_bInfraredVision || m_bInCutscene)
        return;

    // store color
    const auto red   = m_fInfraredVisionHeatObjectCol.red;
    const auto green = m_fInfraredVisionHeatObjectCol.green;
    const auto blue  = m_fInfraredVisionHeatObjectCol.blue;
    const auto alpha = m_fInfraredVisionHeatObjectCol.alpha;

    // here we go to fuck cold carbon (Explanation: https://sampik.ru/articles/468-pochemu-piratskij-perevod-gtasa-takoj-strannyj.html)
    // gradually changing from red to blue (dead)
    if (ped->m_nPedState == PEDSTATE_DEAD) {
        const auto time = std::abs((int32)(CTimer::GetTimeInMS() - ped->m_nDeathTimeMS));
        const auto delta = (float)time / 10'000.0f;

        m_fInfraredVisionHeatObjectCol.red = std::max(m_fInfraredVisionHeatObjectCol.red - delta, 0.0f);
        m_fInfraredVisionHeatObjectCol.green = 0.0f;
        m_fInfraredVisionHeatObjectCol.blue = std::min(m_fInfraredVisionHeatObjectCol.blue + delta, 1.0f);
    }

    StoreAndSetLightsForInfraredVisionHeatObjects();

    // restore color
    m_fInfraredVisionHeatObjectCol.red   = red;
    m_fInfraredVisionHeatObjectCol.green = green;
    m_fInfraredVisionHeatObjectCol.blue  = blue;
    m_fInfraredVisionHeatObjectCol.alpha = alpha;
}

// 0x701410
void CPostEffects::InfraredVisionRestoreLightsForHeatObjects() {
    if (m_bInfraredVision && !m_bInCutscene) {
        RestoreLightsForInfraredVisionHeatObjects();
    }
}

// 0x704150
void CPostEffects::Fog() {
    static auto& s_FogRadius = StaticRef<float>(0xC402E4);
    static auto& s_FogAngle  = StaticRef<float>(0xC402DC);

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(rwFILTERLINEAR));

    s_FogRadius = FindPlayerSpeed().SquaredMagnitude() <= sq(0.06f)
        ? std::max(s_FogRadius - CTimer::GetTimeStep() / 4.0f, 0.0f)
        : std::min(s_FogRadius + CTimer::GetTimeStep() / 4.0f, 160.0f);

    const auto skyBottom = CTimeCycle::GetCurrentSkyBottomColor();
    for (auto i = 0; i < 10; i++) {
        const auto angle = DegreesToRadians(36.0f * static_cast<float>(i) + s_FogAngle);

        DrawQuad(
            std::cos(angle) * (SCREEN_WIDTH / 4.0f + s_FogRadius) + SCREEN_WIDTH / 2.0f - SCREEN_WIDTH / 3.0f,
            std::sin(angle) * (SCREEN_HEIGHT / 4.0f + s_FogRadius) + SCREEN_HEIGHT / 2.0f - SCREEN_HEIGHT / 3.0f,
            2.0f * SCREEN_WIDTH / 3.0f,
            2.0f * SCREEN_HEIGHT / 3.0f,
            skyBottom.r,
            skyBottom.g,
            skyBottom.b,
            11,
            RwTextureGetRaster(CClouds::ms_vc.texture)
        );
    }

    for (auto i = 0; i < 10; i++) {
        const auto angle = -DegreesToRadians(36.0f * static_cast<float>(i) + s_FogAngle);

        DrawQuad(
            std::cos(angle) * (SCREEN_WIDTH * 0.35f + s_FogRadius) + SCREEN_WIDTH / 2.0f - SCREEN_WIDTH / 3.0f,
            std::sin(angle) * (SCREEN_HEIGHT * 0.35f + s_FogRadius) + SCREEN_HEIGHT / 2.0f - SCREEN_HEIGHT / 3.0f,
            2.0f * SCREEN_WIDTH / 3.0f,
            2.0f * SCREEN_HEIGHT / 3.0f,
            skyBottom.r,
            skyBottom.g,
            skyBottom.b,
            11,
            RwTextureGetRaster(CClouds::ms_vc.texture)
        );
    }

    s_FogAngle += CTimer::GetTimeStep() / 6.0f;
    ImmediateModeRenderStatesReStore();
}

// 0x702F40
void CPostEffects::CCTV() {
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, RWRSTATE(rwTEXTUREADDRESSCLAMP));
    RwCameraEndUpdate(Scene.m_pRwCamera);
    RwRasterPushContext(CPostEffects::m_RasterFrontBuffer);
    RwRasterRenderFast(RwCameraGetRaster(Scene.m_pRwCamera), 0, 0);
    RwRasterPopContext();
    RsCameraBeginUpdate(Scene.m_pRwCamera);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(true));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, RWRSTATE(false));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, RWRSTATE(true));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, RWRSTATE(false));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, CPostEffects::m_RasterFrontBuffer);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(true));
    RwRenderStateSet(rwRENDERSTATESRCBLEND, RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDINVSRCALPHA));
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();

    const auto lineHeight  = static_cast<uint32>(2.0f * SCREEN_STRETCH_Y(1.0f));
    const auto linePadding = 2 * lineHeight;
    const auto numLines    = static_cast<uint32>(SCREEN_HEIGHT) / linePadding;
    for (auto i = 0u, y = 0u; i < numLines; i++, y += linePadding) {
        DrawQuad(
            0.0f,
            (float)(y),
            SCREEN_WIDTH,
            static_cast<float>(lineHeight),
            m_CCTVCol.r,
            m_CCTVCol.g,
            m_CCTVCol.b,
            255,
            m_RasterFrontBuffer
        );
    }
    ImmediateModeRenderStatesReStore();
}

// 0x7037C0
void CPostEffects::Grain(int32 strengthMask, bool update) {
    static auto& s_NumberOfReseeds = StaticRef<uint32>(0xC4031C);
    if (update) {
        auto* pixels = RwRasterLock(m_GrainRaster, 0, rwRASTERLOCKWRITE);

        // std::srand(CTimer::GetTimeInMS() + OS_TimeMS())
        std::srand(CTimer::GetCurrentTimeInCycles() / CTimer::GetCyclesPerMillisecond());
        for (auto i = 0u, reSeedCounter = 0u; i < sq(GRAIN_TEXTURE_DIM); i++) {
            if (++reSeedCounter >= 100) {
                reSeedCounter = 0;
                std::srand(CTimer::GetTimeInMS() + OS_TimeMS() + ++s_NumberOfReseeds);
            }
            pixels[4 * i] = pixels[4 * i + 1] = pixels[4 * i + 2] = pixels[4 * i + 3] = static_cast<uint8>(CGeneral::GetRandomNumber());
        }
        RwRasterUnlock(m_GrainRaster);
    }

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, RWRSTATE(rwTEXTUREADDRESSWRAP));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(rwFILTERLINEAR));

    const auto ux = SCREEN_STRETCH_X(1.5f), uy = SCREEN_HEIGHT / SCREEN_WIDTH * ux;

    ms_imf.quad[0].u = 0.0f;
    ms_imf.quad[0].v = 0.0f;
    ms_imf.quad[1].u = ux;
    ms_imf.quad[1].v = 0.0f;
    ms_imf.quad[2].u = 0.0f;
    ms_imf.quad[2].v = uy;
    ms_imf.quad[3].u = ux;
    ms_imf.quad[3].v = uy;
    DrawQuad(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 255, 255, 255, strengthMask, m_GrainRaster);
    ms_imf.quad[0].u = 0.0f;
    ms_imf.quad[0].v = 0.0f;
    ms_imf.quad[1].u = 1.0f;
    ms_imf.quad[1].v = 0.0f;
    ms_imf.quad[2].u = 0.0f;
    ms_imf.quad[2].v = 1.0f;
    ms_imf.quad[3].u = 1.0f;
    ms_imf.quad[3].v = 1.0f;
    ImmediateModeRenderStatesReStore();
}

// 0x7030A0
void CPostEffects::SpeedFX(float speed) {
    struct SpeedFXSetting {
        float Speed;
        int32 Passes;
        int32 Blur;
        int32 Shake;
    };
    // 0x8D5190 - Must be sorted by speed
    constexpr auto SPEED_FX_SETTINGS = std::to_array<SpeedFXSetting>({
        { 0.60f, 1, 4, 0 },
        { 0.70f, 2, 4, 0 },
        { 0.80f, 3, 4, 0 },
        { 0.90f, 3, 4, 0 },
        { 0.93f, 4, 4, 1 },
        { 0.96f, 4, 4, 2 },
        { 1.00f, 5, 4, 3 },
    });

    const auto lookDir               = TheCamera.GetActiveCam().m_nDirectionWasLooking;
    const auto isLookingBehind       = lookDir == LOOKING_DIRECTION_BEHIND;
    const auto isLookingUnk3         = lookDir == LOOKING_DIRECTION_UNKNOWN_3;

    // 0x7030F0 - The fastest setting the speed reaches
    auto       setting   = SpeedFXSetting{};
    const auto settings  = SPEED_FX_SETTINGS | rngv::reverse;
    const auto IsReached = [speed](const SpeedFXSetting& s) {
        return speed >= s.Speed;
    };
    if (const auto it = rng::find_if(settings, IsReached); it != settings.end()) {
        setting = *it;
    }

    // 0x703128
    if (isLookingBehind || isLookingUnk3) {
        setting.Blur /= 2;
        setting.Shake = 0;
    }

    if (setting.Passes <= 0) {
        return;
    }

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();

    // 0x70317C
    float shakeU{}, shakeV{};
    if (setting.Shake > 0) {
        const auto shake = (float)setting.Shake * 0.004f;
        shakeU           = CGeneral::GetRandomNumberInRange(0.0f, ms_imf.fFrontBufferU2 * shake);
        shakeV           = CGeneral::GetRandomNumberInRange(0.0f, ms_imf.fFrontBufferV2 * shake);
    }

    // 0x7031E6
    const auto du = ms_imf.fFrontBufferU2 * (float)setting.Blur * 0.0025f;
    const auto dv = ms_imf.fFrontBufferV2 * (float)setting.Blur * 0.0025f;

    // Offsets of the 4 corners (top left, top right, bottom left, bottom right), each pass moves them further out
    float u0 = du, u1 = -du, u2 = du, u3 = -du;
    float v0 = dv, v1 = dv, v2 = -dv, v3 = -dv;
    for (auto i = 0; i < setting.Passes; i++) {
        // 0x703250 - Blur only towards the side the camera looks at
        if (isLookingBehind) {
            u1 = u3 = 0.0f;
            v0 = v1 = v2 = v3 = 0.0f;
        }
        if (isLookingUnk3) {
            u0 = u2 = 0.0f;
            v0 = v1 = v2 = v3 = 0.0f;
        }

        // 0x7032FC - NOTE: The original shakes the 3rd vertex's V by the U shake too (0x703382)
        DrawQuadSetUVs(
            ms_imf.fFrontBufferU1 + u0 + shakeU,
            ms_imf.fFrontBufferV1 + v0 + shakeV,
            ms_imf.fFrontBufferU2 + u1 - shakeU,
            ms_imf.fFrontBufferV1 + v1 + shakeV,
            ms_imf.fFrontBufferU1 + u2 + shakeU,
            ms_imf.fFrontBufferV2 + v2 - shakeU,
            ms_imf.fFrontBufferU2 + u3 - shakeU,
            ms_imf.fFrontBufferV2 + v3 - shakeV
        );
        DrawQuad(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 255, 255, 255, m_SpeedFXAlpha, m_RasterFrontBuffer);

        // 0x7033DA
        u0 += du;
        v0 += dv;
        u1 -= du;
        v1 += dv;
        u2 += du;
        v2 -= dv;
        u3 -= du;
        v3 -= dv;
    }

    // 0x703446
    DrawQuadSetUVs(0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    ImmediateModeRenderStatesReStore();
}

// 0x702F00
void CPostEffects::DarknessFilter(int32 alpha) {
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    DrawQuad(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 0, alpha, nullptr);
    ImmediateModeRenderStatesReStore();
}

// 0x703650
void CPostEffects::ColourFilter(RwRGBA pass1, RwRGBA pass2) {
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     RWRSTATE(rwFILTERNEAREST));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RWRSTATE(m_RasterFrontBuffer));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,          RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,         RWRSTATE(rwBLENDONE));

    RwIm2DVertexSetRealRGBA(&cc_vertices[0], pass1.red, pass1.green, pass1.blue, pass1.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[1], pass1.red, pass1.green, pass1.blue, pass1.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[2], pass1.red, pass1.green, pass1.blue, pass1.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[3], pass1.red, pass1.green, pass1.blue, pass1.alpha);
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, cc_vertices.data(), std::size(cc_vertices), cc_indices.data(), std::size(cc_indices) / 2); // size 4 and 6

    RwIm2DVertexSetRealRGBA(&cc_vertices[0], pass2.red, pass2.green, pass2.blue, pass2.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[1], pass2.red, pass2.green, pass2.blue, pass2.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[2], pass2.red, pass2.green, pass2.blue, pass2.alpha);
    RwIm2DVertexSetRealRGBA(&cc_vertices[3], pass2.red, pass2.green, pass2.blue, pass2.alpha);
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, cc_vertices.data(), std::size(cc_vertices), cc_indices.data(), std::size(cc_indices) / 2); // size 4 and 6

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(rwFILTERLINEAR));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,   RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,  RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RWRSTATE(NULL));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,      RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,     RWRSTATE(rwBLENDINVSRCALPHA));
}

// 0x702080
void CPostEffects::Radiosity(int32 intensityLimit, int32 filterPasses, int32 renderPasses, int32 intensity) {
    auto width  = m_RadiosityPixelsX;
    auto height = m_RadiosityPixelsY;

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     RWRSTATE(rwFILTERNEAREST));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RWRSTATE(m_RasterFrontBuffer));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,          RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,         RWRSTATE(rwBLENDINVSRCALPHA));

    const auto recipNearClip = 1.0f / RwCameraGetNearClipPlane(Scene.m_pRwCamera);
    const auto rasterWidth   = (float)RwRasterGetWidth(m_RasterFrontBuffer);
    const auto rasterHeight  = (float)RwRasterGetHeight(m_RasterFrontBuffer);

    // Sets everything but the colour and the UVs
    const auto SetVertexPos = [&](RwD3D9Vertex* vtx, float x, float y) {
        RwIm2DVertexSetScreenX(vtx, x);
        RwIm2DVertexSetScreenY(vtx, y);
        RwIm2DVertexSetScreenZ(vtx, 0.0f);
        RwIm2DVertexSetRecipCameraZ(vtx, recipNearClip);
    };
    const auto SetVertex = [&](RwD3D9Vertex* vtx, float x, float y, RwUInt32 color, float u, float v) {
        SetVertexPos(vtx, x, y);
        RwIm2DVertexSetU(vtx, u, recipNearClip);
        RwIm2DVertexSetV(vtx, v, recipNearClip);
        vtx->emissiveColor = color;
    };
    const auto GetNextVertices = [] {
        return &aRadiosityVertexBuffer[std::exchange(uiTempBufferVerticesStored, uiTempBufferVerticesStored + 2)];
    };

    // 0x702101 - Only the UVs of these stay: the intensity limit quad below doesn't set any
    uiTempBufferVerticesStored = 0;
    SetVertexPos(&aRadiosityVertexBuffer[0], 0.0f, 0.0f);
    RwIm2DVertexSetU(&aRadiosityVertexBuffer[0], 0.0f, recipNearClip);
    RwIm2DVertexSetV(&aRadiosityVertexBuffer[0], 0.0f, recipNearClip);
    SetVertexPos(
        &aRadiosityVertexBuffer[1],
        m_RadiosityStripCopyMode ? SCREEN_WIDTH : (float)width,
        m_RadiosityStripCopyMode ? SCREEN_HEIGHT : (float)height
    );
    RwIm2DVertexSetU(&aRadiosityVertexBuffer[1], 1.0f, recipNearClip);
    RwIm2DVertexSetV(&aRadiosityVertexBuffer[1], 1.0f, recipNearClip);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, RWRSTATE(TRUE));

    // 0x7021B1 - Downscale passes
    if (filterPasses > 0) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(rwFILTERLINEAR));
        for (auto i = 0; i < filterPasses; i++) {
            const auto prevWidth  = width;
            const auto prevHeight = height;
            width /= 2;
            height /= 2;

            auto* const vertices = GetNextVertices();
            SetVertex(&vertices[0], 0.0f, 0.0f, 0xFFFFFFFF, (float)m_RadiosityFilterUCorrection / rasterWidth, (float)m_RadiosityFilterVCorrection / rasterHeight);
            SetVertex(&vertices[1], (float)(width + 1), (float)(height + 1), 0xFFFFFFFF, (float)prevWidth / rasterWidth, (float)prevHeight / rasterHeight);
        }
    }

    // 0x702671 - Intensity limit
    RwRenderStateSet(rwRENDERSTATESRCBLEND,  RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, RWRSTATE(rwBLENDINVSRCALPHA));
    {
        auto* const vertices = GetNextVertices();
        SetVertexPos(&vertices[0], 0.0f, 0.0f);
        SetVertexPos(&vertices[1], (float)(width + 1), (float)(height + 1));
        RwIm2DVertexSetIntRGBA(&vertices[0], intensityLimit, intensityLimit, intensityLimit, 128);
        RwIm2DVertexSetIntRGBA(&vertices[1], intensityLimit, intensityLimit, intensityLimit, 128);
    }

    // 0x70272D - Render passes
    if (renderPasses > 0) {
        if (uiTempBufferVerticesStored > 2) {
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, aRadiosityVertexBuffer, uiTempBufferVerticesStored);
        }
        uiTempBufferVerticesStored = 0;
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, RWRSTATE(m_RadiosityLinearFilter ? rwFILTERLINEAR : rwFILTERMIPNEAREST));

        // 0x702771
        const RwUInt32 color = !m_RadiosityStripCopyMode && m_RadiosityDebug
            ? 0xFFFFFFFF
            : (RwUInt32)intensity << 24;
        for (auto i = 0; i < renderPasses; i++) {
            auto* const vertices = GetNextVertices();
            SetVertex(&vertices[0], 0.0f, 0.0f, color, 0.0f, 0.0f);
            SetVertex(&vertices[1], SCREEN_WIDTH, SCREEN_HEIGHT, color, (float)width / rasterWidth, (float)height / rasterHeight);
        }
    }

    // 0x702E79
    if (uiTempBufferVerticesStored > 2) {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, aRadiosityVertexBuffer, uiTempBufferVerticesStored);
    }
    uiTempBufferVerticesStored = 0;

    RwRenderStateSet(rwRENDERSTATEFOGENABLE,         RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      RWRSTATE(TRUE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RWRSTATE(nullptr));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, RWRSTATE(FALSE));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,          RWRSTATE(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,         RWRSTATE(rwBLENDINVSRCALPHA));
}

// 0x700BE0
void CPostEffects::SetSpeedFXManualSpeedCurrentFrame(float value) {
    m_SpeedFXManualSpeedCurrentFrame = std::clamp(value, 0.0f, 1.0f);
}

// 0x7046E0
void CPostEffects::Render() {
    ZoneScoped;

    static auto& s_CurrentStrength    = StaticRef<int32>(0xC40328);
    static auto& s_WaterGreen         = StaticRef<float>(0xC40324);
    static auto& s_WaitForOneFrame    = StaticRef<bool>(0xC40321);
    static auto& s_SavePhotoToGallery = StaticRef<bool>(0xC40320);

    if (m_bDisableAllPostEffect) {
        return;
    }

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, RWRSTATE(rwTEXTUREADDRESSCLAMP));
    RwCameraEndUpdate(Scene.m_pRwCamera);
    RwRasterPushContext(CPostEffects::m_RasterFrontBuffer);
    RwRasterRenderFast(RwCameraGetRaster(Scene.m_pRwCamera), 0, 0);
    RwRasterPopContext();
    RsCameraBeginUpdate(Scene.m_pRwCamera);

    auto& s_ExtraMult = ScopedStaticRef<float>(0xC4032C, 0xC40330, 1, 0.35f);

    if (m_bFog) {
        Fog();
    }

    auto [pass1, pass2] = CTimeCycle::GetPostFxColors();
    if (m_bNightVision || m_bInfraredVision) {
        pass1.Set(64, 64, 64);
        pass2.Set(64, 64, 64);
    }
    pass1.ScaleRGB(gfLaRiotsLightMult);

    auto colorMultFactor = 1.0f;
    if (auto* player = FindPlayerPed()) {
        const auto step   = CTimer::GetTimeStep() * SCREEN_EXTRA_MULT_CHANGE_RATE;
        auto lightFromCol = player->GetLightingFromCol(false);

        if (std::abs(lightFromCol - s_ExtraMult) >= step) {
            lightFromCol = lightFromCol <= s_ExtraMult 
                ? s_ExtraMult - step
                : s_ExtraMult + step;
        }
        s_ExtraMult = std::min(lightFromCol, SCREEN_EXTRA_MULT_BASE_CAP);
        colorMultFactor += (1.0f - s_ExtraMult / SCREEN_EXTRA_MULT_BASE_CAP) * SCREEN_EXTRA_MULT_BASE_MULT;
    }

    constexpr auto COLOR1_MULT = 1.0f, COLOR2_MULT = 1.0f;
    pass1.ScaleRGB(COLOR1_MULT * colorMultFactor);
    pass2.ScaleRGB(COLOR2_MULT * colorMultFactor);

    if (m_bColorEnable) {
        ColourFilter(pass1, pass2);
    }

    if (m_bDarknessFilter && !m_bNightVision && !m_bInfraredVision) {
        DarknessFilter(m_DarknessFilterAlpha);
        Radiosity(m_DarknessFilterRadiosityIntensityLimit, 0, 2, 255);
    }

    if (m_bSpeedFXTestMode) {
        SetSpeedFXManualSpeedCurrentFrame(1.0f);
    }

    if (m_SpeedFX && m_SpeedFXUserFlag && m_SpeedFXUserFlagCurrentFrame) {
        auto* veh = FindPlayerVehicle();
        if (m_SpeedFXManualSpeedCurrentFrame == 0.0f) {
            if (veh && !notsa::contains({ VEHICLE_TYPE_PLANE, VEHICLE_TYPE_HELI, VEHICLE_TYPE_BOAT, VEHICLE_TYPE_TRAIN }, veh->m_nVehicleType)) {
                bool fxDrawn{};
                if (veh->m_nVehicleType == VEHICLE_TYPE_AUTOMOBILE && veh->handlingFlags.bNosInst && veh->AsAutomobile()->m_fTireTemperature < 0.0f) {
                    const auto dir = veh->GetMoveSpeed().Dot(veh->GetForward());
                    if (dir > 0.2f) {
                        SetSpeedFXManualSpeedCurrentFrame(2.0f * dir * (veh->m_GasPedal + 1.0f));
                        SpeedFX(m_SpeedFXManualSpeedCurrentFrame);
                        fxDrawn = true;
                    }
                }

                if (!fxDrawn && !CCutsceneMgr::ms_running) {
                    SpeedFX(FindPlayerSpeed().Magnitude());
                }
            }
        } else {
            SpeedFX(m_SpeedFXManualSpeedCurrentFrame);
        }
    }
    SetSpeedFXManualSpeedCurrentFrame(0.0f);
    m_SpeedFXUserFlagCurrentFrame  = true;
    m_bInCutscene                  = CCutsceneMgr::ms_running || CCutsceneMgr::ms_cutsceneProcessing;

    if (m_bNightVision) {
        if (!m_bInCutscene) {
            NightVision();
            Grain(m_NightVisionGrainStrength, true);
        }
    } else {
        m_NightVisionSwitchOnFXCount = m_NightVisionSwitchOnFXTime;
    }

    if (m_bInfraredVision && !m_bInCutscene) {
        InfraredVision(m_InfraredVisionCol, m_InfraredVisionMainCol);
        Grain(m_InfraredVisionGrainStrength, true);
    }

    if (m_bRadiosity && !m_bDarknessFilter) {
        if (m_RadiosityBypassTimeCycleIntensityLimit) {
            Radiosity(
                m_RadiosityIntensityLimit,
                m_RadiosityFilterPasses,
                m_RadiosityRenderPasses,
                m_RadiosityIntensity
            );
        } else {
            Radiosity(
                CTimeCycle::GetHighLightMinIntensity(),
                m_RadiosityFilterPasses,
                m_RadiosityRenderPasses,
                m_RadiosityIntensity
            );
        }
    }

    if (m_RainEnable || s_CurrentStrength != 0) {
        const auto rain = 128.0f * CWeather::Rain;
        if (static_cast<float>(s_CurrentStrength) < rain) {
            s_CurrentStrength++;
        } else if (static_cast<float>(s_CurrentStrength) > rain) {
            s_CurrentStrength--;
        }
        s_CurrentStrength = std::max(s_CurrentStrength, 0);

        if (!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() && !CWeather::IsUnderWater() && CGame::CanSeeOutSideFromCurrArea() && TheCamera.GetPosition().z <= 900.0f) {
            Grain(s_CurrentStrength / 4, true);
        }
    }

    if (m_bGrainEnable) {
        Grain(m_GrainStrength[0], true);
    }

    // 0x705099
    if (m_bHeatHazeFX || CWeather::UnderWaterness >= m_fWaterFXStartUnderWaterness) {
        HeatHazeFX(1.0f, false);
    } else if (CWeather::HeatHaze > 0.0f) {
        HeatHazeFX(CWeather::HeatHazeFXControl, false);
    } else if (g_fxMan.m_bHeatHazeEnabled) {
        HeatHazeFX(1.0f, true);
    }

    if (m_waterEnable || CWeather::UnderWaterness >= m_fWaterFXStartUnderWaterness) {
        CRGBA color{ m_WaterCol };
        color.r = std::min(color.r + 184, 255);
        color.g = static_cast<uint8>(std::min(float(color.g) + s_WaterGreen + 184.0f, 255.0f));
        color.b = std::min(color.b + 184, 255);

        const auto depthDarkness = m_bWaterDepthDarkness
            ? 1.0f - std::min(CWeather::WaterDepth, m_WaterFullDarknessDepth) / m_WaterFullDarknessDepth
            : 0.0f;
        color.ScaleRGB(depthDarkness);

        s_WaterGreen = std::min(s_WaterGreen + CTimer::GetTimeStep(), 24.0f);

        UnderWaterRipple(
            color,
            SCREEN_STRETCH_X(s_WaterGreen / 24.0f * m_XOffset),
            SCREEN_STRETCH_Y(m_YOffset),
            m_WaterStrength,
            m_WaterSpeed,
            m_WaterFreq
        );
    } else {
        s_WaterGreen = 0.0f;
    }

    if (m_bCCTV) {
        CCTV();
    }

    if (CWeapon::ms_bTakePhoto && FrontEndMenuManager.m_bIsSaveDone) {
        CWeapon::ms_bTakePhoto = false;
        m_bSavePhotoFromScript = false;
    }

    if (s_WaitForOneFrame) {
        if (CWeapon::ms_bTakePhoto) {
            s_WaitForOneFrame = true;
            CTimer::Suspend();
            if (s_SavePhotoToGallery) {
                CVisibilityPlugins::RenderWeaponPedsForPC();
                CVisibilityPlugins::ResetWeaponPedsForPC();
                CFileMgr::SetDirMyDocuments();

                auto photoIdx = 0;
                do {
                    notsa::format_to_sz(gString, "Gallery\\gallery{}.jpg", ++photoIdx);
                } while (fs::exists(gString));

                JPegCompressScreenToFile(TheCamera.m_pRwCamera, gString);
                CFileMgr::SetDir("");
            }
            CTimer::Resume();

            if (!FrontEndMenuManager.m_bActivateMenuNextFrame) {
                CSpecialFX::bSnapShotActive = true;
                CSpecialFX::SnapShotFrames  = false;
            }
            s_SavePhotoToGallery   = false;
            CWeapon::ms_bTakePhoto = false;
            m_bSavePhotoFromScript = false;
        }
    } else if (CWeapon::ms_bTakePhoto) {
        if (FrontEndMenuManager.m_bSavePhotos) {
            s_SavePhotoToGallery = true;
        }
        s_WaitForOneFrame = true;
    }
}
