// STAND-IN: GameManagement::cTagParticipant. Class, base and field names from the RuffKing PDB; CD2's factory
// (0x828547F0) allocates 0x310 bytes, stores the table at 0, the cNetRoleObject table at 0x230 and initialises
// m_nPoints (+0x250), m_bCarryingOrb (+0x254), m_fOrbScoreDuration (+0x258), the pulse/ping flags at +0x260/+0x261,
// the two particle-effect pointers at +0x264/+0x268, the pickup game object at +0x270 and a word at +0x300.
#ifndef GAMEMANAGEMENT_CTAGPARTICIPANT_H
#define GAMEMANAGEMENT_CTAGPARTICIPANT_H

#include <xtl.h>
#include <xnamath.h>
#include "GameManagement/cGameModeParticipant.h"
#include "Audio/cPickupGameObject.h"
#include "cd2/layout.h"

namespace VFX { class cParticleEffectInstance; }

namespace GameManagement
{
    class cTagParticipant : public cGameModeParticipant
    {
    protected:
        unsigned int m_nPoints;                                 // 0x250
        bool m_bCarryingOrb;                                    // 0x254
        float m_fOrbScoreDuration;                              // 0x258
        float m_fOrbScoreTimer;                                 // 0x25C
        bool m_bOrbLastPulseDirection;                          // 0x260
        bool m_bHasStartedMinimapPing;                          // 0x261
        VFX::cParticleEffectInstance *m_pOrbCarrierVFX;         // 0x264
        VFX::cParticleEffectInstance *m_pOrbTrailCarrierVFX;    // 0x268
        Audio::cPickupGameObject m_WwiseGameObject;             // 0x270 (its m_eLoop is the word at +0x300)
        unsigned char m_unknown308[0x310 - 0x308];

    public:
        virtual bool IsVisibleToLocalParticipant(cGameModeParticipant *pLocalParticipant) const override; // 24
        virtual void Term() override;                           // 26
        virtual void OnEndGame() override;                      // 27
        virtual unsigned int RetParticipantColour() const override; // 33
        virtual _XMCOLOR CalcTintColour() override;             // 46
        // RuffKing's overrides, in the slots where CD2's table 0x8215C788 differs from cGameModeParticipant's 0x8215B1C8.
        virtual void ReplicateInitialFields() override;                         // 8: 0x82256F38
        virtual void ReplicateFields() override;                                // 9: 0x828545D0
        virtual unsigned int GetMaxReplicatedFields() const override;           // 23: 0x82889A60 (returns 4)
        virtual void TickUpdate(float dT) override;                             // 30: 0x82854120
        // RuffKing's inline (its copy 0x82A27218); CD2's 0x8287D258 returns the points.
        virtual int RetScore() const override { return static_cast<int>(m_nPoints); } // 31
        virtual etGameModeType RetGameModeType() const override;                // 32: 0x8288F788 (returns 3)
        // CD2 0x82853B60: restores the tables, destroys m_WwiseGameObject and calls ~cGameModeParticipant.
        virtual ~cTagParticipant();
        void DestroyOrbVFX();
        // RuffKing's names. SetCarryingOrb is CD2 0x82853E20; the other two are out of line there, and CD2 expands them in
        // cTagGameMode (0x82852B90, 0x82852CD0).
        bool IsCarryingOrb() const { return m_bCarryingOrb; }
        void SetCarryingOrb(bool bCarryingOrb);
        void SetOrbScoreDuration(float fDuration)
        {
            m_fOrbScoreDuration = fDuration;
            if (IsAuthority())
                SetFieldStateForAllNodes(3);
        }

        CD2_LAYOUT_CHECKS(cTagParticipant,
            CD2_SIZE(cTagParticipant, 0x310)
            CD2_OFFSET(cTagParticipant, m_nPoints, 0x250)
            CD2_OFFSET(cTagParticipant, m_bCarryingOrb, 0x254)
            CD2_OFFSET(cTagParticipant, m_fOrbScoreDuration, 0x258)
            CD2_OFFSET(cTagParticipant, m_fOrbScoreTimer, 0x25C)
            CD2_OFFSET(cTagParticipant, m_pOrbCarrierVFX, 0x264)
            CD2_OFFSET(cTagParticipant, m_pOrbTrailCarrierVFX, 0x268)
            CD2_OFFSET(cTagParticipant, m_WwiseGameObject, 0x270))
    };
}

#endif
