#pragma once

#include "TaskComplex.h"

class CTaskComplexSequence;

class NOTSA_EXPORT_VTABLE CTaskComplexPartner : public CTaskComplex {
public:
    enum class ePartnerState : int8 {
        NOT_READY             = 0,
        WAITING_TO_SYNC       = 1, //!< Stand still, then the lead speaker picks both meeting points
        WAITING_FOR_TARGET_PT = 2, //!< Stand still until we have a point, then walk to it
        GOING_TO_TARGET       = 3, //!< Walk to the point, then turn to face the partner
        AT_TARGET             = 4, //!< Wait for the partner to arrive too
        FINE_TUNING           = 5, //!< Line up with the partner (1m apart, or wait for them)
        DOING_PARTNER_SEQ     = 6, //!< Run the partner sequence
    };

    static constexpr auto Type = TASK_COMPLEX_PARTNER;

    CTaskComplexPartner(const char* commandName, CPed* partner, bool leadSpeaker, float distanceMultiplier, bool makePedAlwaysFacePartner, int8 updateDirectionCount, CVector point);
    ~CTaskComplexPartner() override;

    void  CalcTargetPositions(CPed* ped, CVector* point, CVector* targetPoint);
    int32 GetPartnerState();

    eTaskType    GetTaskType() const override { return Type; } // TODO/BUG: Supposed to return the actual member variable `m_taskId`?
    CTask*       CreateNextSubTask(CPed* ped) override;
    CTask*       CreateFirstSubTask(CPed* ped) override;
    CTask*       ControlSubTask(CPed* ped) override;
    virtual void StreamRequiredAnims();
    virtual void RemoveStreamedAnims();
    virtual CTaskComplexSequence* GetPartnerSequence() = 0;

public:
    static void InjectHooks();

public:
    int32         field_C{};
    int32         field_10{};
    char          m_commandName[32]{};
    int32         m_taskId{};
    CPed::Ref     m_partner{};
    float         m_distanceMultiplier{};
    CVector       m_point{};
    CVector       m_targetPoint{};
    bool          m_leadSpeaker{};
    ePartnerState m_partnerState{ ePartnerState::WAITING_TO_SYNC };
    int8          m_firstToTargetFlag{ -1 };
    int8          m_updateDirectionCount{};
    bool          m_taskCompleted{};
    bool          m_makePedAlwaysFacePartner{};
    char          m_animBlockName[16]{};
    bool          m_requiredAnimsStreamedIn{};
    int16         m_goToPointFrameCounter{}; // 0x70 - Frames spent in the go-to-point stage (reset by CreateNextSubTask, aborts after 150)
};

VALIDATE_SIZE(CTaskComplexPartner, 0x74);
