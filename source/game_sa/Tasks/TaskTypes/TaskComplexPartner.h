#pragma once

#include "TaskComplex.h"

class CTaskComplexSequence;

enum class ePartnerState : int8 {
    PICK_POINTS = 1,  //!< Stand still, then the lead speaker picks both meeting points
    WAIT_FOR_POINT,   //!< Stand still until we have a point, then walk to it
    GO_TO_POINT,      //!< Walk to the point, then turn to face the partner
    WAIT_FOR_PARTNER, //!< Wait for the partner to arrive too
    LINE_UP,          //!< Line up with the partner (1m apart, or wait for them)
    PLAY_SEQUENCE,    //!< Run the partner sequence
};

class NOTSA_EXPORT_VTABLE CTaskComplexPartner : public CTaskComplex {
public:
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
    ePartnerState m_partnerState{ ePartnerState::PICK_POINTS };
    int8          m_firstToTargetFlag{ -1 };
    int8          m_updateDirectionCount{};
    bool          m_taskCompleted{};
    bool          m_makePedAlwaysFacePartner{};
    char          m_animBlockName[16]{};
    bool          m_requiredAnimsStreamedIn{};
    int16         m_goToPointFrameCounter{}; // 0x70 - Frames spent in the go-to-point stage (reset by CreateNextSubTask, aborts after 150)
};

VALIDATE_SIZE(CTaskComplexPartner, 0x74);
