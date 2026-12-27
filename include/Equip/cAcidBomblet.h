// Equip::cAcidBomblet (Crackdown 2): base cCWSatchelCharge (CD2's inheritance registrar 0x82FCEDC8 and RuffKing),
// size 0xB00 (class-factory registrar). RuffKing's fields sit 0xA0 lower in CD2 after the shared satchel tail:
// m_fScale 0xAE0, m_fMaximumScale 0xAE4, the four fade/cleanup times 0xAE8..0xAF4. The prototype's fields are 0x20
// higher than RuffKing's (CD2 HandleAttributes 0x826192F0 stores 0x430..0x468).
#ifndef EQUIP_CACIDBOMBLET_H
#define EQUIP_CACIDBOMBLET_H

#include "fun_runtime/class.h"
#include "fun_runtime/vec3.h"
#include "rws/attributes.h"
#include "gom/object_prototype.h"
#include "Equip/cCWSatchelCharge.h"

namespace CHARACTER { class cCharacter; }
namespace Vehicle { class cLandVehicle; }

namespace Equip
{
    class cAcidBomblet : public cCWSatchelCharge
    {
    public:
        // RuffKing names and order; CD2 offsets from HandleAttributes (0x826192F0), size rounded to the Vec3 alignment.
        class cAcidBombletPrototype : public cCWSatchelCharge::cCWSatchelChargePrototype
        {
        public:
            // Inline: MakeNew (0x826187D0) expands the base call and every field store. OldVec3: the constructor
            // stores three floats at 0x430..0x438 and leaves 0x43C untouched (Vec3's w store is absent).
            __forceinline cAcidBombletPrototype(const RWS::CAttributePacket &packet)
                : cCWSatchelChargePrototype(packet),
                  m_vAxisBox(1.0f, 1.0f, 1.0f), m_nLandingVFXID(-1), m_fLandingVFXScale(1.0f),
                  m_fCharacterDamage(0.0f), m_fRadius(1.0f), m_fRadiusSq(1.0f), m_fDuration(1.0f),
                  m_fFadeOutDuration(0.0f), m_fMinScale(1.0f), m_fMaxScale(1.0f)
            {
            }
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            Fun_Runtime::OldVec3 m_vAxisBox;    // 0x430
            int m_nLandingVFXID;                // 0x440
            float m_fLandingVFXScale;           // 0x444
            float m_fCharacterDamage;           // 0x448
            float m_fCriticalPropDamage;        // 0x44C
            float m_fRadius;                    // 0x450
            float m_fRadiusSq;                  // 0x454
            float m_fDuration;                  // 0x458
            float m_fFadeInDuration;            // 0x45C
            float m_fFadeOutDuration;           // 0x460
            float m_fMinScale;                  // 0x464
            float m_fMaxScale;                  // 0x468

            CD2_LAYOUT_CHECKS(cAcidBombletPrototype,
                CD2_SIZE(cAcidBombletPrototype, 0x470)
                CD2_OFFSET(cAcidBombletPrototype, m_vAxisBox, 0x430)
                CD2_OFFSET(cAcidBombletPrototype, m_fCharacterDamage, 0x448)
                CD2_OFFSET(cAcidBombletPrototype, m_fRadius, 0x450)
                CD2_OFFSET(cAcidBombletPrototype, m_fMaxScale, 0x468))
        };

        cAcidBomblet();
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *);
        virtual void TickUpdate(float fDeltaTime);
        virtual void UpdateRenderMatrix();
        virtual void NowStuck();
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcAcidBombletClass;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);

    private:
        void FadeInOut(float fFraction, bool bAlpha, bool bScale);
        void ProximityCheck();
        bool CheckCharacterProximity(const CHARACTER::cCharacter &character) const;
        void DamageCharacter(CHARACTER::cCharacter &character, float fDamage);
        bool DamageVehicle(Vehicle::cLandVehicle &vehicle);

        // RuffKing names, CD2 offsets (RuffKing's 0xB80..0xB94 are 0xA0 lower here).
        float m_fScale;                     // 0xAE0
        float m_fMaximumScale;              // 0xAE4
        unsigned int m_nFadeInStartTime;    // 0xAE8
        unsigned int m_nFadeInCompleteTime; // 0xAEC
        unsigned int m_nFadeOutTime;        // 0xAF0
        unsigned int m_nCleanupTime;        // 0xAF4
        unsigned char m_unmodelledAF8[0xB00 - 0xAF8];

        CD2_LAYOUT_CHECKS(cAcidBomblet,
            CD2_SIZE(cAcidBomblet, 0xB00)
            CD2_OFFSET(cAcidBomblet, m_fScale, 0xAE0)
            CD2_OFFSET(cAcidBomblet, m_fMaximumScale, 0xAE4)
            CD2_OFFSET(cAcidBomblet, m_nFadeInStartTime, 0xAE8)
            CD2_OFFSET(cAcidBomblet, m_nFadeInCompleteTime, 0xAEC)
            CD2_OFFSET(cAcidBomblet, m_nFadeOutTime, 0xAF0)
            CD2_OFFSET(cAcidBomblet, m_nCleanupTime, 0xAF4))
    };
}

#endif // EQUIP_CACIDBOMBLET_H
