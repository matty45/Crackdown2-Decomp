// Hierarchy correction: CD2 debug subobject at 0x120, cBody size 0x250.
// PHYSICS::cBody (Crackdown 2): STAND-IN with shared game/debug bases and selected own fields.
// StaticCreateClass (0x82683318) builds cClass(0x63C, "cBody", 0x250); 0x250 is the size its registrar gives.
#ifndef PHYSICS_CBODY_H
#define PHYSICS_CBODY_H

#include "gom/object_prototype.h"
#include "rws/attributes.h"
#include "fun_runtime/class.h"
#include "gom/game_base.h"
#include "GDb/cDebugPageHandler.h"
#include "PHYSICS/cCollisionListener.h"
#include "Havok/hkMotion.h"
#include "Havok/hkCollidableQualityType.h"

class hkShape;
class hkAabb;
class hkVector4;

namespace PHYSICS
{
    class cPhysicsWorld;

    class cBody : public cGameBase, public GDb::cDebugPageHandler
    {
    public:
        // Name and base from RuffKing. CD2's MakeNew (0x82683298) allocates 0x1F0 bytes, RuffKing's size; the
        // constructor (0x826845A8) builds RuffKing's m_apResources (0xE0), m_ConstructInfo (0xF0) and
        // m_pCollisionData (0x1E0) at the same offsets. The fields are not modelled.
        class cBodyPrototype : public cGameBase::cGameBasePrototype
        {
        public:
            cBodyPrototype(const RWS::CAttributePacket &);
            // CD2's body prototypes have three virtuals of their own, in slots 11 to 13 of every derived prototype's
            // table (0x8211FCB0 for cWeaponProjectilePrototype): 0x826846C8, 0x82457800 and 0x826846A0. RuffKing has
            // the last two (RetCollisionData, IsValidCollisionData); their CD2 bodies return the pointer at 0x1E0 and
            // test it and the word at its +8. The first is CD2's own: it stores into 0x1E0 the result of a virtual
            // call on its argument's member at 0xE0, or 0 (name and parameter type ours).
            virtual void SetCollisionDataFrom(cBodyPrototype *pSource);  // 11
            virtual class cColData *RetCollisionData();                  // 12
            virtual bool IsValidCollisionData();                         // 13
            // CD2 table 0x82131CA4 (installed by the constructor) slot 1: 0x82684698.
            virtual void HandleAttributes(const RWS::CAttributePacket &);

        private:
            unsigned char m_unmodelledE0[0x1E0 - 0xE0];
            // CD2: IsValidCollisionData (0x826846A0) and RetCollisionData read this pointer; its pointee's +8 word is
            // what the validity test checks (RuffKing's m_pCollisionData).
            cColData *m_pCollisionData;
            unsigned char m_unmodelled1E4[0x1F0 - 0x1E4];

            CD2_LAYOUT_CHECKS(cBodyPrototype,
                CD2_SIZE(cBodyPrototype, 0x1F0)
                CD2_OFFSET(cBodyPrototype, m_pCollisionData, 0x1E0))
        };

        // CD2 0x826832F0: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 spawning initializer 0x82FDF730 names placement factory 0x82683300.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        virtual ~cBody();
        // CD2 0x826838B0: primary slot 1, forwards to cGameBase's.
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        // Primary slot 6 (0x826836F8): calls cGameBase's and returns Ret_OK.
        virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
        virtual Fun_Runtime::RetVal Init(const GOM::cSpawner *);
        virtual Fun_Runtime::RetVal Term();
        virtual Fun_Runtime::RetVal Reinitialise(const GOM::cSpawner *);
        virtual Fun_Runtime::RetVal TermForReuse();
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // Primary slots 141..226: cBody's own virtuals. CD2's cBody table (0x8200C938, stored by the constructor
        // 0x82683400) has 227 slots. Names are not recovered yet; vfN is the slot index.
        virtual void vf141(); virtual void vf142(); virtual void vf143(); virtual void vf144(); virtual void vf145(); virtual int vf146(int);
        // Slot 152: RuffKing's CustomiseShapeReferenceFix (vtable_offset 500). CD2 0x826C79E0 inlines
        // hkReferencedObject::removeReference on the shape.
        // CD2's body returns an int (cTransformingCar/cTransformingTruck slot 147, 0x826AB6C0 returns
        // m_anField3C[m_b3606]); the base slot had no recovered signature.
        virtual int vf147(); virtual void vf148(); virtual void vf149(); virtual bool vf150(); virtual void CustomiseShape(hkShape **ppCollisionShape); virtual void CustomiseShapeReferenceFix(hkShape *pCollisionShape);
        // 153/154 are RuffKing's CreateHavokPhysics/DeleteHavokPhysics: cEquipment's (0x82604F98, 0x82604FA0) create
        // the body physics, and delete it only when there is a rigid body, as RuffKing's do; its ResetHavokPhysics
        // (0x82604FB8) calls 154 then 153. Slot 155: CD2 cStaticEnvironment override 0x82808D38 is named
        // FindCollisionResource(GOM::cObjectPrototype*) in IDA; cBody/cStaticBody hold nullsub (0x82580578).
        // Slot 157 is RuffKing's CollisionEvent, the slot after RetCollidableQuality there too: cVehicle's override
        // (0x826D4948) passes both arguments on to its controller's CollisionEvent, as RuffKing's does.
        virtual void CreateHavokPhysics(); virtual void DeleteHavokPhysics(); virtual void FindCollisionResource(GOM::cObjectPrototype *); virtual hkCollidableQualityType RetCollidableQuality(hkMotion::MotionType); virtual void CollisionEvent(float fDamage, cBody *pOtherObject); virtual void vf158();
        virtual void vf159(); virtual void vf160(); virtual void vf161(); virtual void vf162(); virtual void vf163(); virtual void vf164();
        virtual void vf165(); virtual void vf166(); virtual bool vf167(); virtual void vf168(); virtual void vf169(); virtual void vf170();
        // Ret_pRB is the reference name; CD2 slot 172 at 0x82457858 returns m_pRigidBody (+0x224).
        virtual bool NeedsEnvironmentCollision(); virtual hkRigidBody *Ret_pRB(); virtual void vf173(); virtual void GetLocalAABB(hkAabb *) const; virtual void GetWorldAABB(hkAabb *) const; virtual void vf176();
        // Reference names; CD2 0x82683F50 forwards AI world bounds to primary slot 175.
        virtual void GetAIWorldAABB(hkAabb *); virtual void vf178(); virtual void vf179(); virtual void vf180(); virtual void vf181(); virtual void vf182();
        virtual void vf183(); virtual void vf184(); virtual void vf185(); virtual void ForcePosition(hkVector4 &); virtual void vf187(); virtual float vf188();
        // 189/190 are RuffKing's RetSpeed/RetLastSpeed (inline there): CD2's cBody table holds 0x82562A78 and the
        // next function, which return m_fSpeed and m_fLastSpeed; cGrenade::PickUpRequested (0x8261EE50) calls 189 where
        // RuffKing's calls RetSpeed.
        virtual float RetSpeed(); virtual float RetLastSpeed(); virtual void vf191(); virtual void vf192(); virtual void vf193(); virtual void vf194();
        virtual void vf195(); virtual unsigned char RetCollisionLayer(); virtual unsigned short RetCollisionSystemGroup(); virtual void vf198(); virtual void vf199(); virtual void vf200();
        virtual void vf201(); virtual void vf202(); virtual void vf203(); virtual void vf204(); virtual void vf205(); virtual void vf206();
        virtual void vf207(); virtual void vf208(); virtual void vf209(); virtual void vf210(); virtual void SetRecentlyAffectedByExplosion(bool); virtual void vf212();
        virtual void vf213(); virtual void vf214(); virtual void vf215(); virtual void vf216(); virtual void vf217(); virtual void vf218();
        virtual void vf219(); virtual void vf220();
    protected:
        // CD2 primary slot 221; reference name and access, overridden by cBeaconProp at 0x8245C5C8.
        virtual void PreAddToPhysicsWorld();
    public:
        virtual void vf222(); virtual void vf223(); virtual void FullySubmergedEvent();
        virtual void vf225(); virtual void vf226();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 0x82684338: registered as the script method "IsUpsideDown" (name at 0x822F0B34); non-virtual, so
        // callers reach it directly (cCharacterEntityIF::IsVehicleOperable at 0x823F4458 does).
        bool IsUpsideDown();
        static const Fun_Runtime::cClass *ms_pcBodyClass;
        static Fun_Runtime::cClass &StaticCreateClass();
    protected:
        // RuffKing names; CD2 offsets from Init (0x82683680), Reinitialise (0x82683780) and the constructor.
        float m_fSpeed;                             // 0x124
        float m_fLastSpeed;                         // 0x128
        unsigned char m_unknown12C[0x220 - 0x12C];  // RuffKing's m_ConstructInfo is at 0x130 (copied by slot 13)
        cPhysicsWorld *m_pMyWorld;                  // 0x220
        hkRigidBody *m_pRigidBody;                  // 0x224
        unsigned char m_unknown228[0x240 - 0x228];  // RuffKing's m_LastMaterial and m_LastHitMaterial
        // RuffKing's last members, at the offsets CD2's constructor (0x82683400) initializes.
        cCollisionListener m_CollisionListener;     // 0x240
        bool m_bSleeping;                           // 0x24C
        bool m_bSuspended;                          // 0x24D, cleared by TermForReuse (0x82683738)
        unsigned char m_nActivationType;            // 0x24E
        bool m_bHasBeenNearLocalPlayer;             // 0x24F
        // CD2: cBody's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual bool EnterPhysicalState(); // 7: 0x82683A48
        virtual void Slot13(); // 13: 0x826838B8
        virtual void UpdateRenderMatrix(); // 26: 0x82683DC0
        virtual void LeavePhysicalState(); // 27: 0x82683AF0
        virtual void Slot41(); // 41: 0x82684070
        virtual void Slot43(); // 43: 0x82683F70
        virtual void vf114(); // 114: 0x82683838
        virtual Fun_Runtime::cScriptTypeRegistration const * RetScriptTypeRegistration() const; // cSafeDeletable 1: 0x8245AE28
    protected:
        CD2_LAYOUT_CHECKS(cBody,
            CD2_SIZE(cBody, 0x250)
            CD2_OFFSET(cBody, m_fSpeed, 0x124)
            CD2_OFFSET(cBody, m_pMyWorld, 0x220)
            CD2_OFFSET(cBody, m_pRigidBody, 0x224)
            CD2_OFFSET(cBody, m_CollisionListener, 0x240)
            CD2_OFFSET(cBody, m_bSuspended, 0x24D))
    };
}

#endif // PHYSICS_CBODY_H
