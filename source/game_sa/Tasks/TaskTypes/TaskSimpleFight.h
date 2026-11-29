/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#pragma once

#include "TaskSimple.h"
class CAnimBlendAssociation;
class CEntity;
class CPed;
class CPlayerPed;

//! Command given to `CTaskSimpleFight` (`ControlFight`, `m_nNextCommand`, `m_nLastCommand`)
enum class eFightCommand : int32 {
    NONE            = -1,
    IDLE            = 0,
    BLOCK           = 2,
    MOVE_FWD        = 3,
    MOVE_LEFT       = 4,
    MOVE_BACK       = 5,
    MOVE_RIGHT      = 6,
    STEP_FWD        = 7,
    STEP_LEFT       = 8,
    STEP_BACK       = 9,
    STEP_RIGHT      = 10,
    ATTACK_1        = 11,
    ATTACK_2        = 12, //!< Uses the combo of the ped's fighting style
    ATTACK_3        = 13,
    ATTACK_4        = 14,
    END_QUICK       = 15,
    END_RUNAWAY     = 16,
    END_SPRINT_AWAY = 17,
    END_DUCK        = 18,
};

enum eFightAttackType : int8 {
    FIGHT_ATTACK_HIT_1 = 0,
    FIGHT_ATTACK_HIT_2 = 1,
    FIGHT_ATTACK_HIT_3 = 2,
    FIGHT_ATTACK_FIGHT_BLOCK = 3,
    FIGHT_ATTACK_FIGHTIDLE = 4,
};

class NOTSA_EXPORT_VTABLE CMeleeInfo {
public:
    AssocGroupId m_nAnimGroup;
    float  m_fRanges;
    std::array<float, 5> m_fHit;
    std::array<float, 5> m_fChain;
    std::array<float, 5> m_fRadius;
    float  m_fGroundLoop;
    int32  ABlockHit;
    int32  ABlockChain;
    std::array<uint8, 5> m_nHitLevel; //!< Index into `CTaskSimpleFight::m_aHitOffset`
    std::array<uint8, 5> m_nDamage;
    std::array<int32, 5> m_Hit;
    std::array<int32, 5> m_AltHit;
    uint16 m_wFlags;
};
VALIDATE_SIZE(CMeleeInfo, 0x88);

class NOTSA_EXPORT_VTABLE CTaskSimpleFight : public CTaskSimple {
public:
    bool                   m_bIsFinished;
    bool                   m_bIsInControl;
    bool                   m_bAnimsReferenced;
    AssocGroupId           m_nRequiredAnimGroup;
    uint16                 m_nIdlePeriod;
    uint16                 m_nIdleCounter;
    int8                   m_nContinueStrike;
    int8                   m_nChainCounter;
    CEntity*               m_pTargetEntity;
    CAnimBlendAssociation* m_pAnim;
    CAnimBlendAssociation* m_pIdleAnim;
    int8                   m_nComboSet;
    eFightAttackType       m_nCurrentMove;
    uint8                  m_nNextCommand;
    uint8                  m_nLastCommand;

    static inline auto& m_aComboData = StaticRef<std::array<CMeleeInfo, MELEE_COMBO_NUM - MELEE_COMBO_UNARMED_1>>(0xC170D0); // One for each combo in `melee.dat`, `MELEE_COMBO_UNARMED_1` being the first
    static inline auto& m_aHitOffset = StaticRef<std::array<CVector, 7>>(0xC177D0);

public:
    static constexpr auto Type = eTaskType::TASK_SIMPLE_FIGHT;

    CTaskSimpleFight(CEntity* entity, int32 nCommand, uint32 nIdlePeriod = 10000);
    ~CTaskSimpleFight() override;

    eTaskType GetTaskType() const override { return Type; }
    CTask* Clone() const override { return new CTaskSimpleFight(m_pTargetEntity, m_nLastCommand, m_nIdlePeriod); }
    bool MakeAbortable(CPed* ped, eAbortPriority priority = ABORT_PRIORITY_URGENT, const CEvent* event = nullptr) override;
    bool ProcessPed(CPed* ped) override;

    static void LoadMeleeData();

    void BeHitWhileBlocking(CPed* ped1, CPed* ped2, int8, int8);
    void ChooseAttackAI(CPed* ped);
    void ChooseAttackPlayer(CPed* ped);
    bool ControlFight(CEntity* entity, uint8 command);

    void FightHitCar(CPed* ped, CVehicle* vehicle, CVector& posn1, CVector& posn2, int16, int8);
    void FightHitObj(CPed* ped, CObject* object, CVector& posn1, CVector& posn2, int16, int8);
    void FightHitPed(CPed* creator, CPed* victim, CVector& posn1, CVector& posn2, int16);
    void FightSetUpCol(float);
    void FightStrike(CPed* ped, CVector& posn);

    void FindTargetOnGround(CPed* ped);
    void FinishMeleeAnimCB(CAnimBlendAssociation*, void*);

    bool IsComboSet();
    bool IsHitComboSet();

    void GetAvailableComboSet(CPed* ped, int8);
    void GetComboType(char*);
    AssocGroupId GetComboAnimGroupID();
    void GetHitLevel(const char*);
    void GetHitSound(int32);
    void GetRange();
    void GetStrikeDamage(CPed* ped);

    void SetPlayerMoveAnim(CPlayerPed* player);
    void StartAnim(CPed* ped, int32);

private:
    friend void InjectHooksMain();
    static void InjectHooks();

    CTaskSimpleFight* Constructor(CEntity* entity, int32 nCommand, uint32 nIdlePeriod);
    CTaskSimpleFight* Destructor();

};
VALIDATE_SIZE(CTaskSimpleFight, 0x28);
