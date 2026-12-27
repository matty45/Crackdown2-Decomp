// STAND-IN: CD2 names cGrappler; its constructor (0x82631BE0) calls cCWWeapon's at 0x82607FC8.
// StaticCreateClass (0x82631B40) gives size 0xA50. The constructor builds a safe pointer at 0xA10 and a vector at 0xA30
// and clears the byte 0xA20 and the state 0xA40; TickUpdate (0x82631F98) switches on the state (1..5), and SetState
// (0x82632060) stores it and restarts the timer at 0xA44. BeginAttack (0x82633D50) stores the harpoon bolt the weapon
// fires: SpawnBolt (0x82633FF0) creates the prototype "WEPGAD01_Harpoon_BoltRender" under cHarpoonBolt's class, and the
// other functions call the bolt's slots 365 and 366 (RetAttachedObject, RetAttachedCharacter). No reference build has the
// class: the names of its members, methods and states are ours.
#ifndef UNKNOWN_CGRAPPLER_H
#define UNKNOWN_CGRAPPLER_H
#include "Equip/cCWWeapon.h"
#include "Equip/cHarpoonBolt.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/vec3.h"
namespace unknown
{
    class cGrappler : public Equip::cCWWeapon
    {
    public:
        cGrappler(GOM::cObjectPrototype *);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcGrapplerClass;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82631F98
        virtual bool BeginAttack();                // 378: 0x82633D50
        virtual bool InitiateReload();             // 390: 0x82634618
    private:
        enum eState
        {
            STATE_Idle,
            STATE_BoltFlying,   // 0x82632510
            STATE_BoltAttached, // 0x82632BD8
            STATE_PullOwner,    // 0x82632D88
            STATE_PullObject,   // 0x826331C0
            STATE_Release       // 0x826324D8
        };
        void SetState(eState eNewState);     // 0x82632060
        void OnLeaveState(eState eNewState); // 0x826320A8: empty
        void StoreState(eState eNewState);   // 0x826320B8
        void OnEnterState(eState eNewState); // 0x826320D0
        void ReleaseBolt();                  // 0x826320F0
        void TickRelease(float fDeltaTime);
        void TickBoltFlying(float fDeltaTime);
        void TickBoltAttached(float fDeltaTime);
        void TickPullOwner(float fDeltaTime);
        void TickPullObject(float fDeltaTime);
        Equip::cHarpoonBolt *SpawnBolt();    // 0x82633FF0

        // One member: the constructor (0x82631BE0) reaches the vector through the address it took for the safe pointer, and
        // the destructor calls 0x82631F18, a function of its own whose body is the safe pointer's expanded destructor.
        struct tBolt
        {
            Fun_Runtime::cSafeDeletablePointer<Equip::cHarpoonBolt> m_pBolt; // 0x0
            bool m_bAttached;                                               // 0x10: set when the bolt hits something
            Fun_Runtime::Vec3 m_vVelocity;                                  // 0x20
            CD2_LAYOUT_CHECKS(tBolt, CD2_SIZE(tBolt, 0x30)
                CD2_OFFSET(tBolt, m_bAttached, 0x10)
                CD2_OFFSET(tBolt, m_vVelocity, 0x20))
        };
        tBolt m_Bolt;                                                   // 0xA10
        eState m_eState;                                                // 0xA40
        float m_fStateTime;                                             // 0xA44
        CD2_LAYOUT_CHECKS(cGrappler, CD2_SIZE(cGrappler, 0xA50)
            CD2_OFFSET(cGrappler, m_Bolt, 0xA10)
            CD2_OFFSET(cGrappler, m_eState, 0xA40)
            CD2_OFFSET(cGrappler, m_fStateTime, 0xA44))
    };
}
#endif
