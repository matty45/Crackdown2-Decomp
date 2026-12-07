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
        void DestroyOrbVFX();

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
