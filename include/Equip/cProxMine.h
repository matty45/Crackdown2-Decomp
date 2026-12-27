// CD2 constructor 0x8261FA00 confirms the shared base constructor chain.
#include "Equip/cCWSatchelCharge.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
// Equip::cProxMine (Crackdown 2): STAND-IN: constructor-confirmed base; own fields from RuffKing at CD2's offsets.
// StaticCreateClass (0x8261F960) builds cClass(0x13265, "cProxMine", 0xB10); 0xB10 is the size its registrar gives.
#ifndef EQUIP_CPROXMINE_H
#define EQUIP_CPROXMINE_H

#include "fun_runtime/class.h"
#include "fun_runtime/vec3.h"

namespace VFX { class cGlobalLight; class cParticleEffectInstance; }

namespace Equip
{
    class cProxMine : public Equip::cCWSatchelCharge
    {
    public:
        // RuffKing prototype name/base; CD2 Init is primary slot 5 (0x82621758).
        // CD2's MakeNew (0x8261F8E0) allocates 0x480 and calls the constructor (0x82621370) out of line.
        class cProxMinePrototype : public cCWSatchelCharge::cCWSatchelChargePrototype
        {
        public:
            cProxMinePrototype(const RWS::CAttributePacket &);
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

        private:
            unsigned char m_unmodelled430[0x480 - 0x430];

            CD2_LAYOUT_CHECKS(cProxMinePrototype,
                CD2_SIZE(cProxMinePrototype, 0x480))
        };

        // CD2 factory 0x8261F948 forwards only this, without a prototype argument.
        cProxMine();
        // CD2 0x8261F870: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x8261F880: registered-class virtual slot 1.
        virtual bool IsA(const Fun_Runtime::cClass &c) const;
        // CD2 0x8261FB48.
        virtual ~cProxMine();
        // CD2 0x8261F938: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 spawning initializer 0x82FD0470 names placement factory 0x8261f948.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcProxMineClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2: cProxMine's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x82620F40
        virtual void TickUpdate(float fDeltaTime); // 23: 0x8261FD88
        virtual void UpdateRenderMatrix(); // 26: 0x826209F0
        // CD2: cProxMine's replication table holds these where cCWSatchelCharge's has 0x8261C388, 0x8261C5A8, 0x8288A3E0.
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x82620970
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x826209B0
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x82882258

    public:
        // CD2 table 0x82123EF0 differs from cCWSatchelCharge at these inherited slots.
        virtual void Launched(cGameBase *pAttacker); // slot 406: 0x826202B8
        virtual bool Trigger(unsigned char nOrdinal); // slot 413: 0x82620EB0 (CD2 returns false)

    public:
        // CD2 table 0x82123EF0 differs from cCWSatchelCharge at these inherited slots.
        virtual unsigned char RetExplosiveLevelForOwner(const cNonGameBase *pOwner) const; // slot 427: 0x8261FC88
        virtual void SetExplosiveLevel(unsigned int nLevel); // slot 428: 0x8261FBF0
        // CD2's table overrides the corresponding satchel methods; reference names.
    private:
        virtual void NowStuck(); // 432: 0x82620B58
        virtual void Unstick(); // 433: 0x82620DE8
        virtual void Reorient(const Fun_Runtime::Vec3 &, const Fun_Runtime::Vec3 &); // 436: 0x82621368
        // RuffKing's helpers; CD2 expands both into Unstick (no out-of-line copy).
        inline void ReleaseProxLight();
        inline void ReleaseProxVFX();
        inline void CreateProxVFX();
        inline void UpdateProxVFX();
        inline void CreateProxLight();
        inline void UpdateProxLight();
    private:
        // RuffKing's order and names, 0xA0 lower in CD2 (constructor 0x8261FA00 stores each at these offsets).
        VFX::cGlobalLight *m_pProxLight;            // 0xAE0
        VFX::cParticleEffectInstance *m_pProxVFX;   // 0xAE4
        float m_fAngle;                             // 0xAE8
        float m_fCachedRadius;                      // 0xAEC
        Fun_Runtime::Vec3 m_vCachedScale;           // 0xAF0
        float m_fPrimeTimer;                        // 0xB00
        unsigned char m_nFriendlyID;                // 0xB04, constructor 0x8261FA00 stores 0xFF
        int m_nProxEffectID;                        // 0xB08
        char m_nProxLightID;                        // 0xB0C
        unsigned char m_unmodelledB0D[0xB10 - 0xB0D];
        CD2_LAYOUT_CHECKS(cProxMine,
            CD2_SIZE(cProxMine, 0xB10)
            CD2_OFFSET(cProxMine, m_pProxLight, 0xAE0)
            CD2_OFFSET(cProxMine, m_fAngle, 0xAE8)
            CD2_OFFSET(cProxMine, m_vCachedScale, 0xAF0)
            CD2_OFFSET(cProxMine, m_nFriendlyID, 0xB04)
            CD2_OFFSET(cProxMine, m_nProxEffectID, 0xB08)
            CD2_OFFSET(cProxMine, m_nProxLightID, 0xB0C))
    };
}

#endif // EQUIP_CPROXMINE_H
