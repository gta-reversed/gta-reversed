#pragma once

class CStencilShadowObject;

class CStencilShadows {
public:
    static void InjectHooks();

    static void Init();
    static void Shutdown();
    static void Process(CVector& cameraPos);

    // NOTSA/FIX_BUGS: It was named GraphicsLowQuality for some reason
    static bool GraphicsHighQuality();

    static void UpdateHierarchy(CStencilShadowObject*& firstAvailable, CStencilShadowObject*& firstActive, CStencilShadowObject* newOne);
    static bool RegisterStencilShadows(CVector& cameraPos, bool doNotCreateNew);

    static void RenderStencilShadows();
    static bool RenderForVehicle(CStencilShadowObject* object);
    static bool RenderForObject(CStencilShadowObject* object);
    static void Render(const CRGBA& color);
    static void RenderBuffer(const CVector& pos);
    static void SunSetPositionFromEntity(const RwObject* object);

    static void sub_710CC0(int32 indices, int32 vertices);

public:
    static inline auto& m_StencilShadowObjects             = StaticRef<std::array<CStencilShadowObject, 64>>(0xC6A198);

    static inline auto& pFirstAvailableStencilShadowObject = StaticRef<CStencilShadowObject*>(0xC6A168);
    static inline auto& pFirstActiveStencilShadowObject    = StaticRef<CStencilShadowObject*>(0xC6A16C);
};
