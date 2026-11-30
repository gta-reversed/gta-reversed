#include "StdInc.h"

#include "InterestingEvents.h"

auto& g_InterestingEvents = StaticRef<CInterestingEvents>(0xC0B058);

/*
 * Commented hooks aren't tested.
 * */
void CInterestingEvents::InjectHooks() {
    RH_ScopedClass(CInterestingEvents);
    RH_ScopedCategoryGlobal();

    RH_ScopedInstall(Constructor, 0x6023A0, { .Reversed = false });
    RH_ScopedInstall(Destructor, 0x856880, { .Reversed = false });
    RH_ScopedInstall(Add, 0x602590);
    RH_ScopedInstall(ScanForNearbyEntities, 0x605A30, { .Reversed = false });
    RH_ScopedInstall(GetInterestingEvent, 0x6028A0, { .Reversed = false });
    RH_ScopedInstall(InvalidateEvent, 0x602960);
    RH_ScopedInstall(InvalidateNonVisibleEvents, 0x6029C0);
}

// 0x6023A0
CInterestingEvents::CInterestingEvents()
{
    m_nFlags = 0;
    m_b2 = true;
    m_b4 = true;
    m_b8 = true;

    /* Everything missing from here is initialized in the header */

    const auto SetOptions = [=](auto type, auto priority, auto delay, uint32 end = 0) {
        m_nPriorities[+type] = priority;
        m_nDelays[+type]     = delay;
        m_nEndsOfTime[+type] = end;
    };

    SetOptions(TInterestingEvent::EType::NONE, 5, 2'000);
    SetOptions(TInterestingEvent::EType::PEDS_CHATTING, 1, 5'000);
    SetOptions(TInterestingEvent::EType::PED_SUNBATHING, 1, 5'000);
    SetOptions(TInterestingEvent::EType::PED_USING_ATTRACTOR, 1, 5'000);
    SetOptions(TInterestingEvent::EType::PROZZY_NEARBY, 2, 3'000);
    SetOptions(TInterestingEvent::EType::COP_NEARBY, 2, 3'000);
    SetOptions(TInterestingEvent::EType::CRIMINAL_NEARBY, 2, 3'000);
    SetOptions(TInterestingEvent::EType::GANG_MEMBER_NEARBY, 2, 3'000);
    SetOptions(TInterestingEvent::EType::SEXY_CAR, 4, 3'000);
    SetOptions(TInterestingEvent::EType::SEXY_PED, 4, 3'000);
    SetOptions(TInterestingEvent::EType::PLANE_FLYBY, 5, 6'000);
    SetOptions(TInterestingEvent::EType::PED_REVIVED, 6, 6'000);
    SetOptions(TInterestingEvent::EType::EMERGENCY_SERVICES_ARRIVED, 6, 8'000);
    SetOptions(TInterestingEvent::EType::PANICKED_PED, 6, 5'000);
    SetOptions(TInterestingEvent::EType::MAD_DRIVER, 5, 6'000);
    SetOptions(TInterestingEvent::EType::PED_RUN_OVER, 9, 6'000);
    SetOptions(TInterestingEvent::EType::PED_KNOCKED_OFF_BIKE, 9, 6'000);
    SetOptions(TInterestingEvent::EType::CAR_CRASH, 8, 6'000);
    SetOptions(TInterestingEvent::EType::ROAD_RAGE, 7, 6'000);
    SetOptions(TInterestingEvent::EType::FIST_FIGHT, 6, 5'000);
    SetOptions(TInterestingEvent::EType::CAR_JACKING, 7, 6'000);
    SetOptions(TInterestingEvent::EType::HELICOPTER_OVERHEAD, 8, 8'000);
    SetOptions(TInterestingEvent::EType::GUNSHOT_FIRED, 9, 5'000);
    SetOptions(TInterestingEvent::EType::GANG_ATTACKING_PED, 9, 6'000);
    SetOptions(TInterestingEvent::EType::GANG_FIGHT, 9, 6'000);
    SetOptions(TInterestingEvent::EType::COP_KILLING_CRIMINAL, 9, 6'000);
    SetOptions(TInterestingEvent::EType::SWAT_TEAM_ABSEILING, 9, 8'000);
    SetOptions(TInterestingEvent::EType::EXPLOSION, 10, 4'000);
    SetOptions(TInterestingEvent::EType::PED_GOT_KILLED, 10, 4'000);
}

CInterestingEvents* CInterestingEvents::Constructor() {
    this->CInterestingEvents::CInterestingEvents();
    return this;
}

// 0x856880
CInterestingEvents::~CInterestingEvents() {
    for (auto& event : m_Events) {
        CEntity::ClearReference(event.entity);
    }
}

CInterestingEvents* CInterestingEvents::Destructor() {
    this->CInterestingEvents::~CInterestingEvents();
    return this;
}

// 0x602590
void CInterestingEvents::Add(TInterestingEvent::EType type, CEntity* entity) {
    if (!m_b1 || !entity)
        return;

    NOTSA_LOG_DEBUG("type={}, model={}", (int32)(type), entity->m_nModelIndex);

    const auto& camPos = CCamera::GetActiveCamera().m_vecSource;
    if (m_CurrentFrameCounter != CTimer::GetFrameCounter()) {
        m_CurrentFrameCounter = CTimer::GetFrameCounter();

        CPlayerPed* player = FindPlayerPed();
        const auto& playerPos = player->GetPosition();
        vec148 = playerPos - camPos;
        vec148.z = 0.f;
        if (vec148.NormaliseAndMag() == 0.f) {
            vec148 = player->GetMatrix().GetForward();
        }
        m_vecCenter = (vec148 * m_fRadius) + playerPos;
    }

    CVector2D distance = m_vecCenter - entity->GetPosition();
    if (distance.SquaredMagnitude() > m_fRadius * m_fRadius)
        return;

    CVector vec0 = vec148 * entity->GetPosition();
    CVector vec1 = vec148 * camPos;
    if (!m_b2 && vec0.ComponentwiseSum() - vec1.ComponentwiseSum() < 0.f)
        return;

    if (!CWorld::GetIsLineOfSightClear(camPos, entity->GetPosition(), true, false, false, false, false, true, false))
        return;

    uint32 time = CTimer::GetTimeInMS();
    for (auto index = 0; index < MAX_INTERESTING_EVENTS; index++) {
        TInterestingEvent& event = m_Events[index];
        if (event.entity) {
            if (m_nPriorities[+type] < m_nPriorities[+event.type] && CTimer::GetTimeInMS() <= event.time + static_cast<uint32>(m_nDelays[+event.type]))
                continue;
            if (CTimer::GetTimeInMS() <= m_nEndsOfTime[+type] || m_nInterestingEvent == index)
                continue;
        } else {
            event.type = TInterestingEvent::EType::NONE;
        }

        CEntity::SafeCleanUpRef(event.entity);
        event.type = type;
        event.entity = entity;
        event.time = time;
        entity->RegisterReference(&event.entity);
        if (m_b8)
            m_nEndsOfTime[+type] = time + (m_nDelays[+type] >> 1);
        else
            m_nEndsOfTime[+type] = time;
        break;
    }
}

// 0x605A30
void CInterestingEvents::ScanForNearbyEntities() {
    ZoneScoped;

    return plugin::CallMethod<0x605A30, CInterestingEvents*>(this);

    if (!m_b1)
        return;

    const auto UPDATE_INTERVAL = 500;
    if (CTimer::GetTimeInMS() - m_nLastScanTimeUpdate < UPDATE_INTERVAL) {
        return;
    }
    m_nLastScanTimeUpdate = CTimer::GetTimeInMS();

    CPlayerPed* player = FindPlayerPed();
    if (m_CurrentFrameCounter != CTimer::GetFrameCounter()) {
        m_CurrentFrameCounter = CTimer::GetFrameCounter();
        const auto& camPos = CCamera::GetActiveCamera().m_vecSource, playerPos = player->GetPosition();
        vec148 = playerPos - camPos;
        vec148.z = 0.f;
        if (vec148.NormaliseAndMag() == 0.f)
            vec148 = player->GetMatrix().GetForward();
        m_vecCenter = (vec148 * m_fRadius) + playerPos;
    }

    auto v0 = std::max(static_cast<int>(std::floor((m_vecCenter.x - m_fRadius) * 50.0f + 60.0f)), 0);
    auto v1 = std::max(static_cast<int>(std::floor((m_vecCenter.y - m_fRadius) * 50.0f + 60.0f)), 0);
    auto v2 = std::min(static_cast<int>(std::floor((m_vecCenter.x + m_fRadius) * 50.0f + 60.0f)), 119);
    auto v3 = std::min(static_cast<int>(std::floor((m_vecCenter.y + m_fRadius) * 50.0f + 60.0f)), 119);

    int32 startSectorX = CWorld::GetSectorX(m_vecCenter.x - m_fRadius);
    int32 startSectorY = CWorld::GetSectorY(m_vecCenter.y - m_fRadius);
    int32 endSectorX   = CWorld::GetSectorX(m_vecCenter.x + m_fRadius);
    int32 endSectorY   = CWorld::GetSectorY(m_vecCenter.y + m_fRadius);

    assert(v0 == startSectorX);
    assert(v1 == startSectorY);
    assert(v2 == endSectorX);
    assert(v3 == endSectorY);

    CWorld::AdvanceCurrentScanCode();
    player->SetCurrentScanCode();

    for (int32 sectorY = startSectorY; sectorY <= endSectorY; ++sectorY) {
        for (int32 sectorX = startSectorX; sectorX <= endSectorX; ++sectorX) {
            auto& rs = CWorld::GetRepeatSector(sectorX, sectorY);

            for (auto* const ped : rs.Peds) {
                if (ped->IsScanCodeCurrent())
                    continue;

                ped->SetCurrentScanCode();

                if (ped->m_nPedState == PEDSTATE_DEAD)
                    continue;

                CEntity* entity;
                if (ped->bInVehicle) {
                    entity = ped->m_pVehicle;
                } else {
                    entity = ped;
                }

                switch (ped->m_nPedType) {
                case PED_TYPE_COP:
                    Add(TInterestingEvent::EType::COP_NEARBY, entity);
                    break;
                case PED_TYPE_CRIMINAL:
                    Add(TInterestingEvent::EType::CRIMINAL_NEARBY, entity);
                    break;
                case PED_TYPE_PROSTITUTE:
                    Add(TInterestingEvent::EType::PROZZY_NEARBY, entity);
                    break;
                default:
                    if (IsPedTypeGang(ped->m_nPedType)) {
                        Add(TInterestingEvent::EType::GANG_MEMBER_NEARBY, entity);
                    }
                    break;
                }
            }

            for (auto* const vehicle : rs.Vehicles) {
                if (vehicle->IsScanCodeCurrent())
                    continue;

                vehicle->SetCurrentScanCode();
                if (vehicle->physicalFlags.bRenderScorched != 0)
                    continue;

                if (!vehicle->m_pDriver)
                    continue;

                auto style = vehicle->m_autoPilot.m_nCarDrivingStyle;
                if (!style)
                    continue;

                if (style == DRIVING_STYLE_DRIVINGMODE_AVOIDCARS_STOPFORPEDS_OBEYLIGHTS)
                    continue;

                Add(TInterestingEvent::EType::MAD_DRIVER, vehicle);
            }
        }
    }
}

// 0x6028A0
TInterestingEvent* CInterestingEvents::GetInterestingEvent() {
    return plugin::CallMethodAndReturn<TInterestingEvent*, 0x6028A0, CInterestingEvents*>(this);

    uint32 start = CTimer::GetTimeInMS(), end = CTimer::GetTimeInMS();
    if (!m_b4 && m_nInterestingEvent != -1)
        return nullptr;

    TInterestingEvent* result = &m_Events[m_nInterestingEvent];
    if (result->entity && CTimer::GetTimeInMS() < result->time + static_cast<uint32>(m_nDelays[+result->type])) {
        return result;
    }

    // update
    uint8 prevPriority = 0;
    int8 interesting = -1;
    for (auto i = 0; i < MAX_INTERESTING_EVENTS; i++, start = end) {
        TInterestingEvent& event = m_Events[i];
        if (!event.entity)
            continue;

        if (static_cast<uint16>(CGeneral::GetRandomNumber()) >= 128) {
            if (m_nPriorities[+event.type] <= prevPriority)
                continue;

            if (start >= event.time + static_cast<uint32>(m_nDelays[+result->type]))
                continue;
        }

        prevPriority = m_nPriorities[+event.type];
        interesting = i;
    }
    m_nInterestingEvent = interesting;

    return interesting == -1 ? nullptr : &m_Events[m_nInterestingEvent];
}

// 0x602960
void CInterestingEvents::InvalidateEvent(const TInterestingEvent* event) {
    for (auto index = 0; index < MAX_INTERESTING_EVENTS; index++) {
        TInterestingEvent* tevent = &m_Events[index];
        if (tevent != event)
            continue;

        tevent->time = 0;
        CEntity::ClearReference(tevent->entity);
        if (m_nInterestingEvent == index) {
            m_nInterestingEvent = -1;
        }
    }
}

// 0x6029C0
void CInterestingEvents::InvalidateNonVisibleEvents() {
    const auto& camPos = CCamera::GetActiveCamera().m_vecSource;
    for (auto i = 0; i < MAX_INTERESTING_EVENTS; i++) {
        TInterestingEvent& event = m_Events[i];
        if (!event.entity)
            continue;

        CVector pos = event.entity->GetPosition();
        if (CWorld::GetIsLineOfSightClear(camPos, pos, true, false, false, false, false, true, false))
            continue;

        event.time = 0;
        CEntity::ClearReference(event.entity);
        if (m_nInterestingEvent == i) {
            m_nInterestingEvent = -1;
        }
    }
}
