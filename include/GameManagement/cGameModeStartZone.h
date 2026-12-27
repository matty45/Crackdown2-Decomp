// STAND-IN: reference inheritance and fields, confirmed by the CD2 constructor and getters.
#ifndef GameManagement_cGameModeStartZone_H
#define GameManagement_cGameModeStartZone_H

#include "cd2/layout.h"
#include "GameManagement/cGameModeTriggerZone.h"
#include "network/cReplicatedClass.h"

namespace GameManagement
{
    class cGameModeSession;

    // RuffKing's enum.
    enum etStartZoneState
    {
        eSZS_Locked = 0,
        eSZS_Unavailable,
        eSZS_Available_OutsidePlayerRadius,
        eSZS_Available_InsidePlayerRadius,
    };

    class cGameModeStartZone : public cGameModeTriggerZone, public cReplicatedClass
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual void Destruct();
        virtual void TickStartZone(float);
        // CD2 replication slot 3 (table 0x82160098); its body reads the per-node byte array at 0x390.
        virtual void CalculateLOD(int);
        virtual unsigned char RetMaxNumParticipants() const;
        // CD2 primary table 0x82160018 ends with CreateGameSession at slot 30.
        virtual cGameModeSession *CreateGameSession();
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual void OnPlayerEnter(CHARACTER::cCharacter *);
        virtual void OnPlayerLeave(CHARACTER::cCharacter *);
        virtual bool IsStartZone() const;
        virtual cGameModePrototype *RetGameModePrototype() const;
        virtual unsigned char RetMinimumAgilityLevel() const;
        virtual unsigned char RetMinNumParticipants() const;
        // Reference overrides for the CD2 replication interface at +0x120.
        virtual bool IsSequential() const;
        virtual bool IsOwnedLocally();
        virtual void SetPingedFieldStatesForNode(unsigned char);
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const;
        virtual unsigned int GetMaxReplicatedFields() const;
        // CD2 replication table 0x82160098, slot 16; folded getter at 0x82882258.
        virtual unsigned int GetNumObjectIDBits() const;
    public:
        // Out of line: CD2 0x821D2840 (MakeNew calls it).
        cGameModeStartZone();

        // Out of line in RuffKing (0x82A370E8); CD2 expands it with cMiniGameTier::Unlock (0x82840AC0).
        void UnLock() { m_eStartZoneState = eSZS_Unavailable; }
        // Out of line in RuffKing (0x82A37268); CD2 expands it in cGameModeManager::Load (0x82840B30). Its body needs the
        // manager, so it follows that class (GameManagement/cGameModeManager.h).
        void LoadFinishTime(unsigned int nFinishTime_msec);
        unsigned int RetBestFinishTime_msec() const { return m_nBestFinishTime_msec; }

    private:
        // RuffKing's name: CD2 0x82883960.
        void TryToUnlockMissionTier();

        Fun_Runtime::cString m_sGameModeName;
        cGameModePrototype *m_pGameModePrototype;
        unsigned char m_nMinimumAgilityLevel;
        unsigned char m_nMinNumParticipants;
        unsigned char m_nMaxNumParticipants;
        unsigned char m_unmodelled373[0x388 - 0x373];
        etStartZoneState m_eStartZoneState;                     // 0x388
        unsigned char m_unmodelled38C[0x390 - 0x38C];
        // CD2 constructor 0x821D2840 XMemSets 16 bytes here; the name is descriptive, ours.
        unsigned char m_abNodeConnected[16];       // 0x390
        unsigned char m_unmodelled3A0[0x3AC - 0x3A0];
        unsigned int m_nBestFinishTime_msec;                    // 0x3AC
        unsigned char m_unmodelled3B0[0x3D0 - 0x3B0];

        CD2_LAYOUT_CHECKS(cGameModeStartZone, CD2_SIZE(cGameModeStartZone, 0x3D0)
            CD2_OFFSET(cGameModeStartZone, m_sGameModeName, 0x350)
            CD2_OFFSET(cGameModeStartZone, m_pGameModePrototype, 0x36C)
            CD2_OFFSET(cGameModeStartZone, m_nMinimumAgilityLevel, 0x370)
            CD2_OFFSET(cGameModeStartZone, m_nMinNumParticipants, 0x371)
            CD2_OFFSET(cGameModeStartZone, m_nMaxNumParticipants, 0x372)
            CD2_OFFSET(cGameModeStartZone, m_eStartZoneState, 0x388)
            CD2_OFFSET(cGameModeStartZone, m_abNodeConnected, 0x390)
            CD2_OFFSET(cGameModeStartZone, m_nBestFinishTime_msec, 0x3AC))

    };
}

#endif
