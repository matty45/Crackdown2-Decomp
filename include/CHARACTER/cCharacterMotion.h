// STAND-IN: RuffKing cCharacterMotion derives from cNetDynamicBody. CD2 constructor 0x82308218 calls
// cNetDynamicBody's constructor, installs primary table 0x8200FA90 (347 slots), and retains its secondary bases.
// Descriptor 0x8229FDC8 gives size 0x11F0; fields beyond the 0x7A0 base remain unmodelled.
#ifndef CHARACTER_CCHARACTERMOTION_H
#define CHARACTER_CCHARACTERMOTION_H
#include "PHYSICS/cNetDynamicBody.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdoll.h"
#include "fun_runtime/vec3.h"
namespace CHARACTER
{
    class cCharacterMotion : public PHYSICS::cNetDynamicBody
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcCharacterMotionClass;
        // cScriptHost slot 1, table 0x82113EB0; descriptor named by 0x82FAE158.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        virtual const Fun_Runtime::cClass &RetClass() const;
        // RuffKing names this fieldless prototype base; CD2's character prototype base occupies 0x280 bytes.
        class cCharacterMotionPrototype : public PHYSICS::cDynamicBody::cDynamicBodyPrototype
        {
        public:
            cCharacterMotionPrototype(const RWS::CAttributePacket &);
            // CD2 table 0x82113F98 (its deleting destructor 0x823BC538 and the derived prototype's destructor
            // 0x822EEB60 store it) slots 1 and 5: 0x825520F8, 0x82552100.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            // CD2: cCharacterMotionPrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual void Slot3(); // cStreamingResourceClient 3: 0x8254DFE8
            virtual void Slot4(); // cStreamingResourceClient 4: 0x8254DF98
        public:
            CD2_LAYOUT_CHECKS(cCharacterMotionPrototype, CD2_SIZE(cCharacterMotionPrototype, 0x280))
        };
        // Inherited slots where CD2's table (0x8200FA90) holds an address cNetDynamicBody's (0x82131E80) does not; names
        // and signatures are the bases'.
        virtual void ForceTransform(const Fun_Runtime::Mtx &mTransform);                                  // 43: 0x82551318
        virtual const Fun_Runtime::Vec3 &RetLinearVelocityRef() const;                                  // 47: 0x82551AF0
        virtual void GetCenterPosition(Fun_Runtime::Vec3 *pCenter) const;                                   // 101: 0x82551498
        virtual float RetMass() const;                                   // 107: 0x823AC650
        virtual void ZeroVelocities();                                   // 108: 0x82551AC0
        virtual void ForceLinearVelocity(Fun_Runtime::OldVec3 const &);                                   // 109: 0x823B34F0
        virtual void ForceAngularVelocity(Fun_Runtime::Vec3 const &AngVel);                                   // 111: 0x82551860
        virtual void ApplyPointImpulse(Fun_Runtime::Vec3 const &vImpulse, Fun_Runtime::Vec3 const &vPoint);                                   // 117: 0x822D0380
        virtual float RetHeight() const;                                   // 118: 0x82537D68
        virtual float RetRadius() const;                                   // 119: 0x822160A8
        virtual hkCollidable const *RetPtrCollidable() const;                                   // 120: 0x82537F40
        virtual const bool HasCollidable() const;                                   // 121: 0x82537F58
        virtual hkRigidBody *Ret_pRB();                         // 172: 0x82537E08
        virtual void GetLocalAABB(hkAabb *) const;              // 174: 0x82551E20
        virtual void GetWorldAABB(hkAabb *) const;              // 175: 0x82551F50
        virtual const float RetHeading() const;                                   // 188: 0x82551520
        virtual unsigned short RetCollisionSystemGroup();       // 197: 0x82537F70
        virtual void ApplyLinearImpulseHK(const hkVector4 &Force);                                   // 228: 0x82387FC0
        virtual void ApplyForceHK(float dt, const hkVector4 &Force);                                   // 231: 0x82537CA8
        virtual float RetGravity();                                   // 238: 0x82550670
        virtual const hkShape *RetPtrShape() const;                                   // 270: 0x82537E58
        // Own slots 314..346. Names/signatures are unresolved; CD2's last six entries are pure.
        // RuffKing declares InitVariables first among them; cCharacter's table 0x821130C8 holds it at this slot.
        virtual void InitVariables();
        virtual void vf315();
        virtual void vf316();
        virtual void vf317();
        virtual void vf318();
        virtual void vf319(Fun_Runtime::Vec3 &position) const;
        virtual void vf320();
        virtual void vf321();
        virtual void vf322();
        virtual void vf323();
        virtual void vf324();
        virtual void vf325();
        virtual void vf326();
        virtual void vf327();
        virtual void vf328();
        virtual void vf329();
        virtual void vf330();
        virtual void vf331();
        virtual void vf332();
        virtual void vf333();
        virtual void vf334();
        virtual float vf335() const;
        virtual void vf336();
        virtual void vf337();
        virtual void vf338();
        virtual void vf339();
        virtual void vf340();
        virtual void vf341() = 0;
        virtual void vf342() = 0;
        virtual void vf343() = 0;
        virtual void vf344() = 0;
        virtual void vf345() = 0;
        virtual void vf346() = 0;

        // RuffKing's names. CD2 consults the ragdoll's by-value flags before it forwards effects-velocity calls to the
        // controller; bodies 0x825512C0/0x82551910/0x82551960/0x82551A60 confirm the flags at +0x524/+0x525.
        bool IsUsingRagdollPosition() const;
        // RuffKing's (out of line there, 0x82518528); CD2 expands it in IsUsingRagdollPosition (0x825512C0).
        bool IsUsingRagdoll() const
        {
            if (m_pRagdoll)
                return m_pRagdoll->m_bUsingRagdoll;
            return false;
        }
        void SetEffectsVelocity(const Fun_Runtime::Vec3 &velocity);
        void AddEffectsVelocity(const Fun_Runtime::Vec3 &velocity);
        const Fun_Runtime::Vec3 &RetEffectsVelocity();
        float RetEffectsYVelocity();
        // RuffKing's inline getter (returns m_StateData.m_fAverage2DVelocity); CD2 inlines it at 0x824B6490.
        float Ret2DAverageVelocity() const { return m_fAverage2DVelocity; }
        // RuffKing's; CD2's body is out of this file's range at 0x82399980 (Reaper::TryAcidLob calls it).
        bool IsOnGround() const;
    private:
        unsigned char m_unmodelled7A0[0x7C0 - 0x7A0];
    public:
        // RuffKing's m_HeadTransform (0x7E0 there, 0x20 above CD2's): PLAYER::cPlayer::GetBodyMatrix (0x82724448)
        // copies this matrix out when the character is neither in a vehicle nor ragdolling.
        Fun_Runtime::Mtx m_HeadTransform;  // 0x7C0
    private:
        unsigned char m_unmodelled800[0x80C - 0x800];
    public:
        // RuffKing's m_pPhantom / m_pRagdoll; CD2 stores the controller at 0x80C (cFrontEndAgent's constructor
        // 0x8289D250 writes its embedded controller there) and the ragdoll at 0x810. Public because CD2's
        // TryJumpSlash/TryJumpBomb read the controller in place (the reference's inline accessor returns it).
        cCharacterController *m_pPhantom; // 0x80C
        cRagDoll *m_pRagdoll;             // 0x810
        // RuffKing's name (0x834 there, 0x20 above CD2's); CD2 0x82724448 tests it just after IsUsingRagdoll.
        bool m_bWouldLikeRagdoll;         // 0x814
    private:
        unsigned char m_unmodelled815[0xDC4 - 0x815];
        // RuffKing's cCharacterStateData::m_fAverage2DVelocity; CD2 0x824B6490 reads the cached float at 0xDC4.
        float m_fAverage2DVelocity;       // 0xDC4 (name from the reference state data)
        unsigned char m_unmodelledDC8[0x1190 - 0xDC8];
    protected:
        // RuffKing's cCharacterMotion::m_fHeading; CD2's RetHeadingDirection (0x823F0360) reads it at 0x1190.
        float m_fHeading;                 // 0x1190
    public:
        // Descriptive inline heading accessor (name ours): CD2's RetHeadingDirection inlines the 0x1190 load.
        float RetHeadingValue() const { return m_fHeading; }
    private:
        unsigned char m_unmodelled1194[0x11F0 - 0x1194];
        CD2_LAYOUT_CHECKS(cCharacterMotion,
            CD2_SIZE(cCharacterMotion, 0x11F0)
            CD2_OFFSET(cCharacterMotion, m_HeadTransform, 0x7C0)
            CD2_OFFSET(cCharacterMotion, m_pPhantom, 0x80C)
            CD2_OFFSET(cCharacterMotion, m_pRagdoll, 0x810)
            CD2_OFFSET(cCharacterMotion, m_bWouldLikeRagdoll, 0x814)
            CD2_OFFSET(cCharacterMotion, m_fAverage2DVelocity, 0xDC4)
            CD2_OFFSET(cCharacterMotion, m_fHeading, 0x1190))
    };
}
#endif

