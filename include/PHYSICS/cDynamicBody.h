#include "fun_runtime/class.h"
// STAND-IN: RuffKing base order; CD2 subobjects at 0x250, 0x294; positional proxy starts at 0x420.
#ifndef CD2_PHYSICS_CDYNAMICBODY_H
#define CD2_PHYSICS_CDYNAMICBODY_H
#include "PHYSICS/cBody.h"
#include "PHYSICS/cIgnitable.h"
#include "Havok/hkEntityActivationListener.h"
#include "fun_runtime/stringc.h"
#include "fun_runtime/safedeletablepointer.h"
namespace CHARACTER { class cCharacter; }
namespace PHYSICS
{
    class cBuoyancyAction;
    class cUsePathPhantom;
    class cDynamicBodyInteractionData;

    class cDynamicBody : public cBody, public cIgnitable, public hkEntityActivationListener
    {
    public:
        // CD2 0x82684BA8: placement factory.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x82684BD0 registered as RetIsOnFire; cIgnitable owns the flag.
        bool RetIsOnFire() const;
        // CD2 0x82684BC0: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // Name and base from RuffKing. CD2's constructor (0x82686DD8) calls cBodyPrototype's (0x826845A8) and initializes
        // 0x1F0..0x27F; cVehiclePrototype's constructor (0x826D95B8) starts its own fields at 0x280, RuffKing's size.
        class cDynamicBodyPrototype : public cBody::cBodyPrototype
        {
        public:
            cDynamicBodyPrototype(const RWS::CAttributePacket &);
            // CD2 table 0x82131E40 (installed by the constructor 0x82686DD8) slot 1: 0x82686F98.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            // CD2 0x82686F00 (outside the scaffolded files): destroys m_strAudioType, then calls cGameBasePrototype's
            // destructor; cVehiclePrototype's destructor (0x826D9730) and four others call it.
            virtual ~cDynamicBodyPrototype();

        private:
            // RuffKing's name, type and offset.
            Fun_Runtime::cStringc m_strAudioType;   // 0x1F0
            unsigned char m_unmodelled20C[0x219 - 0x20C];
        public:
            // RuffKing's name and offset; cProp's RetCollidableQuality (0x8272F1A0) reads it through IsCritical.
            bool m_bIsCritical;                 // 0x219
        private:
            unsigned char m_unmodelled21A[0x280 - 0x21A];

            CD2_LAYOUT_CHECKS(cDynamicBodyPrototype,
                CD2_SIZE(cDynamicBodyPrototype, 0x280)
                CD2_OFFSET(cDynamicBodyPrototype, m_strAudioType, 0x1F0)
                CD2_OFFSET(cDynamicBodyPrototype, m_bIsCritical, 0x219))
        };

        // CD2 0x82684B50 builds the prototype above.
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 0x82684C80 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcDynamicBodyClass;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual ~cDynamicBody();
        // CD2's cDynamicBody table (0x8200D058) holds its own class-name getter in slot 11 (0x8254FF00).
        virtual const char *RetClassName() const;
        virtual void entityDeactivatedCallback(hkEntity *);
        virtual void entityActivatedCallback(hkEntity *);
        // Primary slots 227..303: cDynamicBody's own virtuals. CD2's cDynamicBody table (0x8200D058, stored by the
        // constructor 0x82685050) has 304 slots. Names are not recovered yet; vfN is the slot index.
        virtual void vf227(); virtual void vf228(); virtual void vf229(); virtual void vf230(); virtual void vf231(); virtual void vf232();
        virtual void vf233(); virtual void vf234(); virtual void vf235(float, Fun_Runtime::Vec3 const &); virtual void vf236(float, Fun_Runtime::Vec3 const &, Fun_Runtime::Vec3 const &); virtual void vf237(); virtual void vf238();
        virtual void vf239(); virtual float RetFwdMPH(); virtual void vf241(); virtual void vf242(); virtual void vf243(); virtual void vf244();
        virtual void vf245(); virtual void vf246(); virtual void vf247(); virtual void vf248(); virtual void vf249(); virtual void vf250();
        // Reference SetCarriedByCharacter signature; cProp's 0x8272AB30 and
        // cVehicle's 0x826D4A40 compare its character argument with the local player.
        virtual void vf251(); virtual void vf252(); virtual void vf253(); virtual void SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying); virtual void vf255(); virtual void vf256();
        virtual void vf257(); virtual void ImpactAudio(float fDeltaVelocity); virtual void ScrapeAudio(float fRelativeVelocity); virtual void PickUpAudio(); virtual void WaterEntryAudio(float); virtual void WaterExitAudio(float);
        virtual bool HandleInteraction(cNonGameBase *pNonGameBase, cDynamicBodyInteractionData *pInteractionData); virtual void vf264(); virtual void vf265();
        // Reference name/signature; CD2 vehicle slot 266 searches the BODY part in this clump.
        virtual cFrame RetStartFrame(GameRenderer::cLODClump &pClump);
        virtual void vf267(); virtual void vf268();
        virtual void vf269(); virtual void vf270(); virtual void EnterGhostState() { m_bGhostState = true; SetRecentlyAffectedByExplosion(false); } virtual void vf272(); virtual void vf273(); virtual void vf274();
        virtual void vf275(); virtual void vf276(); virtual void vf277(); virtual void vf278(); virtual void vf279(); virtual bool vf280(const Fun_Runtime::Vec3 &vecPos);
        virtual void vf281(); virtual void vf282(); virtual void vf283();
        // Reference names/signatures; CD2 character overrides consume the incoming water height in f1.
        virtual void TriggerEnterWater(float fWaterLevel);
        virtual void TriggerExitWater(float fWaterLevel);
        virtual void vf286();
        // 288 and 290 are RuffKing's ShouldHaveObjectPathPhantom and CreateObjectPathPhantom (consecutive there with
        // IsInObjectPathPhantom between): cVehicle's 290 (0x826D9408) stores a requested path phantom, as RuffKing's.
        virtual void vf287(); virtual bool ShouldHaveObjectPathPhantom(); virtual void vf289(); virtual void CreateObjectPathPhantom(); virtual void vf291(); virtual bool IsInViewFrustum();
        // 295 and 296 are RuffKing's SpawnAttachedVFX and ReleaseAttachedVFX (consecutive there too): cVehicle's 295
        // (0x826D2F68) spawns the engine and fire-point effects when on fire, as RuffKing's does.
        virtual void vf293(); virtual void vf294(); virtual void SpawnAttachedVFX(); virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); virtual void TerminateAttachedVFX(bool bTermNonCullable); virtual void vf298();
        virtual void vf299(); virtual void vf300(); virtual void vf301(); virtual void vf302(); virtual void vf303();
        // RuffKing's inline query; CD2 inlines it into cVehicle's IsOkToInteract (0x826D6FC8).
        bool IsInWater() { return m_bInWater; }
        // RuffKing's inline (its out-of-line copy 0x8283F218); CD2's cProp::RetCollidableQuality inlines it.
        bool IsCritical()
        {
            return m_pPrototype ? static_cast<cDynamicBodyPrototype *>(m_pPrototype)->m_bIsCritical : false;
        }
    private:
        unsigned char m_unknown298[0x2DC - 0x298];
    protected:
        // RuffKing's names; CD2's inlined cVehicle::IsSufficientlyInWater reads them here.
        cBuoyancyAction *m_pBuoyancyAction;     // 0x2DC
    private:
        unsigned char m_unknown2E0[0x2F4 - 0x2E0];
    protected:
        bool m_bInWater;                        // 0x2F4
    private:
        unsigned char m_unknown2F5[0x2FE - 0x2F5];
    protected:
        // RuffKing's name; CD2's EnterGhostState (0x826862F8, inline: cEquipment's 0x82605B90 expands it) sets it.
        bool m_bGhostState;                     // 0x2FE
    private:
        unsigned char m_unknown2FF[0x380 - 0x2FF];
    protected:
        // RuffKing's name and type; cVehicle's CreateObjectPathPhantom (0x826D9408) stores it here.
        cUsePathPhantom *m_pObjectPathPhantom;  // 0x380
    private:
        unsigned char m_unknown384[0x3A0 - 0x384];
    protected:
        // RuffKing's name and type; CD2's cDynamicBody::SetCarriedByCharacter (0x82296004) links the pointer at +0x3A0,
        // and cVehicle/cHelicopter's HandleTryToExitInteractPermisiionQuery reads its carrier's state flag.
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacter> m_pCarryingCharacter; // 0x3A0
    private:
        unsigned char m_unknown3B0[0x420 - 0x3B0];
        // CD2: cDynamicBody's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x822C5828
        virtual bool EnterPhysicalState(); // 7: 0x82605A38
        virtual void Slot13(); // 13: 0x82729CA8
        virtual void Slot14(); // 14: 0x8272C228
        virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x82608298
        virtual Fun_Runtime::RetVal Init(GOM::cSpawner const *); // 18: 0x8263ACD0
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82325CF8
        virtual void Slot24(); // 24: 0x8272A7F8
        virtual void LeavePhysicalState(); // 27: 0x821D0000
        virtual bool EnterRenderableState(eResourcesType); // 31: 0x822DC0B0
        // RuffKing's body (slot 296 is its ReleaseAttachedVFX); CD2's copy (0x8272A488) lies in cProp's object, as an
        // inline function's would.
        virtual void LeaveRenderableState() { cGameBase::LeaveRenderableState(); ReleaseAttachedVFX(false); } // 32
        virtual void Slot35(); // 35: 0x82686238
        virtual Fun_Runtime::RetVal Reinitialise(GOM::cSpawner const *); // 38: 0x82688148
        virtual Fun_Runtime::RetVal TermForReuse(); // 39: 0x82688198
        virtual Fun_Runtime::Vec3 RetPosition() const; // 46: 0x82686CE0
        virtual void Slot55(); // 54: 0x826862F0
        virtual float TakeDamage(Damage::cDamage &Damage); // 76: 0x8237D638
        virtual void vf101(); // 101: 0x82686D08
        virtual void vf102(); // 102: 0x82292150
        virtual float vf107(); // 107: 0x8236E830
        virtual void vf108(); // 108: 0x82269868
        virtual void vf109(Fun_Runtime::OldVec3 const &); // 109: 0x82687860
        virtual void vf111(); // 111: 0x82209A98
        virtual void vf114(); // 114: 0x82685C48
        virtual void vf115(); // 115: 0x8229DA48
        virtual void vf117(); // 117: 0x8223F228
        virtual void vf118(); // 118: 0x82457988
        virtual void vf119(); // 119: 0x82686D20
        virtual void vf120(); // 120: 0x82271ED0
        virtual void vf121(); // 121: 0x82686D28
        virtual void vf158(); // 158: 0x8272ADB0
        virtual void vf159(); // 159: 0x826865E0
        virtual void vf161(); // 161: 0x82686560
        virtual void vf162(); // 162: 0x826866B0
        virtual void vf166(); // 166: 0x8288FB78
        virtual void vf169(); // 169: 0x82685878
        virtual void vf170(); // 170: 0x826858C0
        virtual void vf183(); // 183: 0x82346D60
        virtual void vf204(); // 204: 0x824579F0
        virtual void vf205(); // 205: 0x824579F8
        virtual void vf206(); // 206: 0x82457A00
        virtual void vf207(); // 207: 0x82457A08
        virtual void vf208(); // 208: 0x82457A10
        virtual void vf209(); // 209: 0x82457A18
        virtual void vf210(); // 210: 0x82457A30
        // RuffKing's name; its cDynamicBody::EnterGhostState sets the ghost flag and calls this with false, as CD2's
        // (0x826862F8) calls slot 211.
        virtual void SetRecentlyAffectedByExplosion(bool); // 211: 0x822C5AB8
        virtual void vf216(); // 216: 0x82685D20
        virtual void vf217(); // 217: 0x82604F40
    protected:
        // RuffKing's names and signatures; CD2 0x82685DC0 / 0x82686090 (outside the scaffolded files), which
        // cEquipment's CreateHavokPhysics/DeleteHavokPhysics call as RuffKing's do.
        void CreateBodyPhysics();
        void DeleteBodyPhysics();
    private:
        CD2_LAYOUT_CHECKS(cDynamicBody,
            CD2_SIZE(cDynamicBody, 0x420)
            CD2_OFFSET(cDynamicBody, m_pBuoyancyAction, 0x2DC)
            CD2_OFFSET(cDynamicBody, m_bInWater, 0x2F4)
            CD2_OFFSET(cDynamicBody, m_bGhostState, 0x2FE)
            CD2_OFFSET(cDynamicBody, m_pObjectPathPhantom, 0x380)
            CD2_OFFSET(cDynamicBody, m_pCarryingCharacter, 0x3A0))
    };
}
#endif

