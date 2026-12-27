// STAND-IN: RuffKing cCWSatchelCharge derives from cExplosiveGrenade.
// CD2 constructor 0x8261A2E0 calls 0x8261D2E0 before initializing its own
// fields. CD2 adds the perception interface at +0x9D0 (descriptive name ours).
// Descriptor 0x8261A248 gives complete size 0xAE0; remaining own fields stay opaque.
#ifndef EQUIP_CCWSATCHELCHARGE_H
#define EQUIP_CCWSATCHELCHARGE_H
#include "Equip/cExplosiveGrenade.h"
#include "AI/cPerceptionClient.h"
namespace Fun_Runtime { class Mtx; }
namespace VFX { class cGlobalLight; }
namespace Equip
{
    class cSatchelChargeTarget;
    class cCWSatchelCharge : public cExplosiveGrenade, public AI::cPerceptionClient
    {
    public:
        // CD2 0x8261A220: placement factory.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x8261A568: restores this class's vtables, then calls the base destructor (out of line: cProxMine's calls it).
        virtual ~cCWSatchelCharge();
        // Name and base from RuffKing. CD2: cCWSatchelCharge::MakeNew (0x8261A1B8) allocates 0x430 and calls this
        // constructor (0x8261CA88), which calls cExplosiveGrenadePrototype's (0x821FE7C8).
        class cCWSatchelChargePrototype : public cExplosiveGrenade::cExplosiveGrenadePrototype
        {
        public:
            cCWSatchelChargePrototype(const RWS::CAttributePacket &);
            // CD2 0x8261CBB8, slot 1 of this prototype's table 0x82123C80 (installed by its constructor at 0x8261CAB4):
            // its own override; cJumpPadPrototype's handler 0x8260EC10 forwards to it.
            virtual void HandleAttributes(const RWS::CAttributePacket &);

        private:
            unsigned char m_unmodelled390[0x430 - 0x390];

            CD2_LAYOUT_CHECKS(cCWSatchelChargePrototype,
                CD2_SIZE(cCWSatchelChargePrototype, 0x430))
        };

        // CD2 0x8261A210: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcCWSatchelChargeClass;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const Fun_Runtime::cClass &RetClass() const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // RuffKing's name; CD2 0x8261B358. cSatchelChargeTarget::UpdateAttachedSatchelCharges calls it for each charge.
        void UpdateAttachment();
        // RuffKing's inline accessor; CD2 cPedestrianBase::OnAttachSatchelCharge (0x824A9B98) expands it (cmpwi on 0xABC).
        cCWSatchelCharge *RetNextAttached() { return m_pNextAttached; }
    protected:
        // The target walks the attached charges' list (UpdateAttachedSatchelCharges, inline below).
        friend class cSatchelChargeTarget;
        // RuffKing's members after the perception base, 0x90 lower in CD2 (the 16-byte alignment of the first matrix puts
        // it at 0x9E0): RetExplosionSurfaceID (0x8261C130) returns the material at +0xAC8 when the stuck flag at +0xACC
        // is set, and CanForceNetTransform (0x8261CA48) first tests the attach object at +0xAC4.
        Fun_Runtime::Mtx m_StuckTransform;                  // 0x9E0
        Fun_Runtime::Mtx m_ExplosionTransform;              // 0xA20
        Fun_Runtime::Mtx m_matAttachOffset;                 // 0xA60
        unsigned int m_nBoneID;                             // 0xAA0
        VFX::cGlobalLight *m_apLight[2];                    // 0xAA4
        unsigned int m_LightFrame[2][2];                    // 0xAAC, RuffKing: cFrame m_LightFrame[2]; not modelled
        cCWSatchelCharge *m_pNextAttached;                  // 0xABC
        cCWSatchelCharge *m_pPrevAttached;                  // 0xAC0
        cSatchelChargeTarget *m_pAttachObject;              // 0xAC4
        unsigned short m_nStuckMaterialId;                  // 0xAC8
        bool m_bHasPostedDetonateEvent;                     // 0xACA
        bool m_bSticky;                                     // 0xACB
        bool m_bStuck;                                      // 0xACC
        unsigned int m_nAttachObjectID;                     // 0xAD0
        unsigned int m_nAttachObjectType;                   // 0xAD4
    private:
        // CD2: cCWSatchelCharge's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x8261B0E8
        virtual bool EnterPhysicalState(); // 7: 0x8261C198
        virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype); // 14: 0x8261A610
        virtual void TickUpdate(float fDeltaTime); // 23: 0x8261A7A0
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x8261A8A8
        virtual void UpdateRenderMatrix(); // 26: 0x8261A988
        virtual void LeavePhysicalState(); // 27: 0x8261C240
        // RuffKing declares the override; its body is cGrenade's, and the linker kept this object's copy.
        virtual void SetAttachedVFXAlpha(float fAlpha); // 140: 0x8261C148
        virtual void EventCollision(PHYSICS::cBody *pOtherBody, const hkContactPoint *pContactPoint); // 158: 0x8261BAB8
        virtual bool IsSleeping(); // 168: 0x8261A688
        virtual void SetStatus(Equip::cEquipment::EQUIP_STATUS); // 316: 0x8261AA20
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x8261C388
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x8261C5A8
        virtual unsigned int GetMaxReplicatedFields() const; // cReplicatedClass 23: 0x8288A3E0
        // CD2 0x8261B180 receives the perception subobject, checks line of sight,
        // and can post an AI event to the observing character.
        virtual bool TestObserver(AI::cCharacterEntityIF *, bool);
        virtual Fun_Runtime::cScriptTypeRegistration const * RetScriptTypeRegistration() const; // cSafeDeletable 1: 0x8260BAE8
    private:
        // CD2: cCWSatchelCharge's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool IsStuck(); // CD2 table 0x821234F8 slot 332: 0x8260BAF8; slot 333 inherits RetTotalAmmo.
        virtual bool CanForceNetTransform() const; // 347: 0x8261CA48
        virtual bool CanReleaseNetOwnershipOnAVExit() const; // 348: 0x827E56A8
    private:
        CD2_LAYOUT_CHECKS(cCWSatchelCharge,
            CD2_SIZE(cCWSatchelCharge, 0xAE0)
            CD2_OFFSET(cCWSatchelCharge, m_pPerceptionRecord, 0x9D4)
            CD2_OFFSET(cCWSatchelCharge, m_StuckTransform, 0x9E0)
            CD2_OFFSET(cCWSatchelCharge, m_pAttachObject, 0xAC4)
            CD2_OFFSET(cCWSatchelCharge, m_bStuck, 0xACC)
            CD2_OFFSET(cCWSatchelCharge, m_nAttachObjectType, 0xAD4))

    public:
        // CD2 table 0x821234F8 differs from cExplosiveGrenade at these inherited slots.
        virtual void vf412(); // slot 412: 0x8288FB78
        virtual void vf414(); // slot 414: 0x8288FB78
        virtual void vf416(int); // slot 416: 0x8261B028
        virtual void ProcessDetonation(); // slot 420: 0x8261C2A0
        virtual void vf422(); // slot 422: 0x827E56A8
        virtual void vf426(); // slot 426: 0x8260BB00
        virtual unsigned short RetExplosionSurfaceID() const; // slot 429: 0x8261C130
        virtual Fun_Runtime::Mtx RetExplosiveOrientation() const; // slot 430: 0x8261C328
        // CD2's table has six further primary slots. Names and signatures follow
        // the reference satchel interface; target bodies/order establish these slots.
        virtual void NowStuck(); // 432: 0x8261ACA0
        virtual void Unstick(); // 433: 0x8261AF68
        virtual void OnAttachedToObject(cSatchelChargeTarget *, const Fun_Runtime::Mtx &); // 434: 0x8261C248
        // Inline: CD2's only copy (0x8260E8B0) lies in cPortableLaunchPad's object, as an inline function's would.
        virtual void OnDetachedFromObject() // 435
        {
            m_pAttachObject = 0;
            if (IsAuthority())
                Unstick();
        }
    protected:
        virtual void Reorient(const Fun_Runtime::Vec3 &, const Fun_Runtime::Vec3 &); // 436: 0x8261AAB0
        virtual bool CanAttachToBody(PHYSICS::cBody *) const; // 437: 0x8288FB78
    };

    // Declared in Equip/cSatchelChargeTarget.h; defined here, where cCWSatchelCharge is complete.
    inline void cSatchelChargeTarget::UpdateAttachedSatchelCharges()
    {
        for (cCWSatchelCharge *pSatchel = m_pFirstSatchel; pSatchel; pSatchel = pSatchel->m_pNextAttached)
            pSatchel->UpdateAttachment();
    }
}
#endif
