#pragma once

#include <Timer.h>

constexpr int8 MAX_INTERESTING_EVENTS = 8;

struct TInterestingEvent {
    enum class EType {
        NONE                       = 0,
        PEDS_CHATTING              = 1,
        PED_SUNBATHING             = 2,
        PED_USING_ATTRACTOR        = 3,
        PROZZY_NEARBY              = 4,
        COP_NEARBY                 = 5,
        CRIMINAL_NEARBY            = 6,
        GANG_MEMBER_NEARBY         = 7,
        SEXY_CAR                   = 8,
        SEXY_PED                   = 9,
        PLANE_FLYBY                = 10,
        PED_REVIVED                = 11,
        EMERGENCY_SERVICES_ARRIVED = 12,
        PANICKED_PED               = 13,
        MAD_DRIVER                 = 14,
        PED_RUN_OVER               = 15,
        PED_KNOCKED_OFF_BIKE       = 16,
        CAR_CRASH                  = 17,
        ROAD_RAGE                  = 18,
        FIST_FIGHT                 = 19,
        CAR_JACKING                = 20,
        HELICOPTER_OVERHEAD        = 21,
        GUNSHOT_FIRED              = 22,
        GANG_ATTACKING_PED         = 23,
        GANG_FIGHT                 = 24,
        COP_KILLING_CRIMINAL       = 25,
        SWAT_TEAM_ABSEILING        = 26,
        EXPLOSION                  = 27,
        PED_GOT_KILLED             = 28,

        NUM_CATEGORIES,
    };

    EType    type;
    uint32   time;
    CEntity* entity;
};

class CInterestingEvents {
public:
    std::array<TInterestingEvent, (size_t)MAX_INTERESTING_EVENTS> m_Events{};
    std::array<uint8, +TInterestingEvent::EType::NUM_CATEGORIES>  m_nPriorities{}; // not sure
    std::array<uint16, +TInterestingEvent::EType::NUM_CATEGORIES> m_nDelays{};     // delays for update (e.g. GetInterestingEvent)
    std::array<uint32, +TInterestingEvent::EType::NUM_CATEGORIES> m_nEndsOfTime{};
    union {
        struct {
            uint8 m_b1 : 1;
            uint8 m_b2 : 1;
            uint8 m_b4 : 1;
            uint8 m_b8 : 1;
        };
        uint8         m_nFlags{};
    };
    uint32            m_CurrentFrameCounter{CTimer::GetFrameCounter() - 1};
    uint32            m_nLastScanTimeUpdate{};
    float             m_fRadius{30.f};
    CVector           m_vecCenter{};
    CVector           vec148{};
    int8              m_nInterestingEvent{-1};

public:
    static void InjectHooks();

    CInterestingEvents();
    CInterestingEvents* Constructor();

    ~CInterestingEvents();
    CInterestingEvents* Destructor();

    void Add(TInterestingEvent::EType type, CEntity* entity);
    void ScanForNearbyEntities();
    TInterestingEvent* GetInterestingEvent();
    void InvalidateEvent(const TInterestingEvent* event);
    void InvalidateNonVisibleEvents();
};

extern CInterestingEvents& g_InterestingEvents;
