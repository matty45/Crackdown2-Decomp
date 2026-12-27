// STAND-IN: GameManagement::cGameModeParticipant. Base chain and the first fields are from the RuffKing PDB
// (cReplicatedClass at +0x0, Network::cNetRoleObject at +0x230, then m_pGameModeSession at +0x238); CD2's cTagParticipant
// constructor (0x828547F0) and methods read 0x238/0x250/0x254, which confirm it. Virtual slots are CD2's: the class's
// table is cTagParticipant's primary table 0x8215C788, whose slot 24 is IsVisibleToLocalParticipant and whose slot 46
// holds cTagParticipant's CalcTintColour; the slots between them that no modelled signature names are vfN.
#ifndef GAMEMANAGEMENT_CGAMEMODEPARTICIPANT_H
#define GAMEMANAGEMENT_CGAMEMODEPARTICIPANT_H

#include <xtl.h>
#include <xnamath.h>
#include "network/cReplicatedClass.h"
#include "network/netrole.h"
#include "GameManagement/cGameModeSession.h"
#include "GameManagement/game_types.h"
#include "cd2/layout.h"

namespace CHARACTER { class cCharacter; }

namespace GameManagement
{
    class cGameMode;
    class cGameModeSession;
    class cGameModeParticipant;
}

namespace GameManagement
{
    class cGameModeParticipant : public cReplicatedClass, public Network::cNetRoleObject
    {
    public:
        virtual bool IsVisibleToLocalParticipant(cGameModeParticipant *pLocalParticipant) const; // 24
        virtual void Init();                                    // 25
        virtual void Term();                                    // 26
        virtual void OnEndGame();                               // 27
        virtual void vf28();                                    // 28
        virtual void vf29();                                    // 29
        virtual void TickUpdate(float dT);                      // 30
        // RuffKing's slots 31/32: CD2's base table 0x8215B1C8 holds 0x827E56A8 (returns 0) and _purecall here, and
        // cTagParticipant's returns its points and the constant 3.
        virtual int RetScore() const;                           // 31
        virtual etGameModeType RetGameModeType() const = 0;     // 32
        virtual unsigned int RetParticipantColour() const;      // 33
        virtual void vf34(); virtual void vf35(); virtual void vf36(); virtual void vf37(); // 34..37
        virtual void vf38(); virtual void vf39(); virtual void vf40(); virtual void vf41(); // 38..41
        virtual void vf42(); virtual void vf43(); virtual void vf44(); virtual void vf45(); // 42..45
        virtual _XMCOLOR CalcTintColour();                      // 46
        // Reference override; CD2's table 0x8215B1C8 slot 9 is 0x8283DF48 (replicates the team field). Slot 47 is the
        // shared empty virtual 0x82580578, which CD2's table holds before cDeathMatchParticipant's new slot 48.
        virtual void ReplicateFields();                         // 9
        // RuffKing's cReplicatedClass overrides; CD2's table 0x8215B1C8 (stored by ~cGameModeParticipant, 0x8283D748)
        // holds them in these slots, where cTimeOfDay's replicated table 0x82147968 holds other addresses.
        virtual void CalculateLOD(int nNodeID);                 // 3: 0x8283DDE0
        virtual bool IsSequential() const;                      // 6: 0x8288FB78 (returns true)
        virtual void ReplicateInitialFields();                  // 8: 0x8283DEF8
        virtual void ReplicateHeaderData();                     // 10: 0x8283DE38
        virtual bool IsOwnedLocally();                          // 14: 0x8283D658
        virtual unsigned int GetNumObjectIDBits() const;        // 16: 0x8288CA00
        virtual void SetPingedFieldStatesForNode(unsigned char); // 20: 0x82580578 (empty)
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const; // 22: 0x825CCEB0 (returns 6)
        virtual unsigned int GetMaxReplicatedFields() const;    // 23: 0x8288FB78 (returns 1, RuffKing's eGMP_Max)
        virtual void vf47();                                    // 47
        // CD2 0x8283D748 (outside the scaffolded files): cTagParticipant's destructor (0x82853B60) calls it after
        // restoring its own tables.
        virtual ~cGameModeParticipant();

    public:
        // Reference name; CD2 inlines it into cTagParticipant::RetParticipantColour (0x82854720).
        cGameMode *RetGameMode() const { return m_pGameModeSession ? m_pGameModeSession->m_pGameMode : 0; }
        // RuffKing's name; CD2 0x821E9848 maps this participant's id to its character.
        CHARACTER::cCharacter *RetCharacter() const;
        // Name after RuffKing's field.
        unsigned char RetParticipantID() const { return m_nParticipantID; }

    protected:
        cGameModeSession *m_pGameModeSession;                   // 0x238
        // RuffKing's m_pHudNameTag (type not modelled), m_nTeamID, m_nParticipantID and m_nPingTimeEnd; names are its.
        // CD2's cDeathMatchParticipant::IsVisibleToLocalParticipant (0x82851690) reads m_nPingTimeEnd at 0x244, and its
        // predicate reads m_nTeamID at 0x240.
        unsigned char m_unknown23C[0x240 - 0x23C];
        char m_nTeamID;                                         // 0x240
        unsigned char m_nParticipantID;                         // 0x241
        unsigned char m_unknown242[0x244 - 0x242];
        unsigned int m_nPingTimeEnd;                            // 0x244

        CD2_LAYOUT_CHECKS(cGameModeParticipant,
            CD2_SIZE(cGameModeParticipant, 0x250)
            CD2_OFFSET(cGameModeParticipant, m_pGameModeSession, 0x238)
            CD2_OFFSET(cGameModeParticipant, m_nTeamID, 0x240)
            CD2_OFFSET(cGameModeParticipant, m_nParticipantID, 0x241)
            CD2_OFFSET(cGameModeParticipant, m_nPingTimeEnd, 0x244))
    };
}

#endif
