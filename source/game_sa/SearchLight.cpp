#include "StdInc.h"
#include "SearchLight.h"

//
// Seems like this class doesn't even exist, the stuff here is actually in `CTheScripts` under different names
//

void CSearchLight::SetTravelToPoint() {
    assert(0);
}

void CSearchLight::SetFollowEntity() {
    assert(0);
}

void CSearchLight::SetPathBetween() {
    assert(0);
}

// Actually CTheScripts::IsPointWithinSearchLight
void CSearchLight::IsLookingAtPos() {
    assert(0);
}

void CSearchLight::GetOnEntity() {
    assert(0);
}

// 0x493900
bool CSearchLight::IsSpottedEntity(uint32 index, const CEntity& entity) {
    const auto idx = CTheScripts::GetActualScriptThingIndex(index, SCRIPT_THING_SEARCH_LIGHT);
    if (idx < 0) {
        return false;
    }
    // NOTE: `CTheScripts::IsPointWithinSearchLight` (0x493280) is not reversed yet
    return plugin::CallAndReturn<bool, 0x493280, const CVector&, int32>(entity.GetPosition(), idx);
}

void CSearchLight::InjectHooks() {
    RH_ScopedClass(CSearchLight);
    RH_ScopedCategoryGlobal();

    RH_ScopedInstall(IsSpottedEntity, 0x493900);
}
