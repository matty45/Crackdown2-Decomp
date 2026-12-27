// CHARACTER::cCharacterInterface (Crackdown 2): STAND-IN, sized to CD2; only what matched code needs so far. Evidence:
//   - Size 0xC0: cClass(0x5ED, "cCharacterInterface", 0xC0). Base cNonGameBase: its constructor 0x8254EC78 calls
//     cNonGameBase's.
//   - m_pCharacter (0x7C) is a Fun_Runtime::cSafeDeletablePointer<cCharacter> (RuffKing's type): its constructor installs the pointer-list vptr,
//     its object pointer is at 0x88, and its destructor unlinks it from the pointed-to object's list.
//   - RetCharacter is inline (no out-of-line copy in RuffKing or CD2): PLAYER::cPlayer::SetAITargeting reads 0x88,
//     null-tests it, subtracts 0x1C (cSafeDeletable's offset in cNonGameBase) and null-tests again.
//   - The sound-event times (RuffKing names; RuffKing has them at 0xD0..0xD8): cAiPlayer's primary vtable slots 112 and
//     113 (0x823EB518, 0x823EB570) do what RuffKing's cAiPlayer::ShouldTriggerFootStepEvent (LOD level at most 1, 10 s)
//     and ShouldTriggerBulletSoundEvent (3 s) do, on 0xA0 and 0xA8; slot 111 (0x8237B148, its own interval) updates
//     0xA4. RuffKing declares the three virtuals as Vocal, FootStep, BulletSound and the fields as FootStep, Vocal,
//     BulletSound, which fits.
//   - cAiPlayer::ShouldTriggerFootStepEvent reads the character's level directly; this interface's script wrapper
//     0x8254E8C8 is registered as "RetLODLevel".
//   - Script setters 0x8254EA80 and 0x8254EA88 name the flags at 0xAE and 0xAF:
//     SetCanShareVehicleWithPlayer and SetCanBePickedUpWhenAlive, respectively.
// g_cCharacterInterface is named after the type it is registered as ("cCharacterInterface", through 0x82772828; see
// AI/cAiPlayer.h). RetScriptTypeRegistration (0x8254E8A8) returns it: slot 1 of the cScriptHost table 0x82113DF4, which
// the constructor installs (0x8254ECC0). 0x8254E8B8 (returns "eLODLevel") is slot 1 of an enum registrar's table.
#ifndef CHARACTER_CCHARACTERINTERFACE_H
#define CHARACTER_CCHARACTERINTERFACE_H

#include "gom/non_game_base.h"
#include "gom/object_prototype.h"
#include "gom/manager.h"
#include "Equip/cEquipment.h"
#include "fun_runtime/safedeletable.h"
#include "fun_runtime/safedeletablepointer.h"
#include "CHARACTER/cCharacter.h"
#include "GangManager/cGangManager.h"
#include "GangManager/cFactionInfo.h"
#include "cd2/layout.h"
namespace Prop { class cTurretBase; }

namespace CHARACTER
{
    // CD2 0x82297EE8 (AngleToVector, outside the scaffolded files): builds a direction from a heading angle.
    Fun_Runtime::Vec3 Ext_82297EE8(float fAngle);

    class cCharacterInterface : public cNonGameBase
    {
    protected:
        Fun_Runtime::cSafeDeletablePointer<cCharacter> m_pCharacter; // 0x7C
    private:
        unsigned char m_pad8C[0x90 - 0x8C];
        Fun_Runtime::Vec3 m_vecCentre;                    // 0x90
    protected:
        float m_fLastFootStepSoundTime;                     // 0xA0
        float m_fLastVocalSoundTime;                        // 0xA4
        float m_fLastBulletSoundTime;                       // 0xA8
    protected:
        // Name ours: the faction index RetRelationship reads (RuffKing reads it from the character).
        // cAiPlayer::vf69 (0x823E8AB8) stores it, so it is protected in CD2.
        unsigned char m_nGang;
        bool m_bInitialState;                               // 0xAD: name ours; initialized false by the constructor
    protected:
        bool m_bCanShareVehicleWithPlayer;
        bool m_bCanBePickedUpWhenAlive;
        bool m_bAlive;                                      // 0xB0 (RuffKing name)
    private:
        unsigned char m_padB1[0xC0 - 0xB1];

    public:
        static const Fun_Runtime::cClass *ms_pcCharacterInterfaceClass;

        // RuffKing: cCharacterInterfacePrototype : cNonGameBase::cNonGameBasePrototype (: GOM::cObjectPrototype), 0x70
        // bytes. CD2's MakeNew (0x8254E810) allocates 0x70 bytes, calls cNonGameBasePrototype's constructor (0x82654118)
        // with the packet and installs the vtables 0x82113E2C (at 0) and 0x821327A4 (at 0x18, shared by every
        // prototype): no fields of its own, and cNonGameBasePrototype adds none (only its HandleAttributes override).
        class cCharacterInterfacePrototype : public cNonGameBase::cNonGameBasePrototype
        {
        public:
            // __forceinline: CD2 inlines this into MakeNew, which this compiler does only when forced
            // (docs/matching-notes.md, "Inlining").
            __forceinline cCharacterInterfacePrototype(const RWS::CAttributePacket &packet)
                : cNonGameBasePrototype(packet) {}
            // CD2: cCharacterInterfacePrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual Fun_Runtime::RetVal Init(RWS::CAttributePacket const &); // 5: 0x8254F970
        };

        // CD2 0x8254EC78 takes no prototype argument; 0x8254E890 is its placement factory.
        cCharacterInterface();
        virtual ~cCharacterInterface();
        static Fun_Runtime::cClass &StaticCreateClass();
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *memory);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 0x824ADBF0 reads the byte at 0xAD through the character's controller pointer; accessor name is ours.
        bool IsInitialState() const { return m_bInitialState; }
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        // CD2 0x8254E8A8: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        void SetCanShareVehicleWithPlayer(bool enabled);
        void SetCanBePickedUpWhenAlive(bool enabled);
        // Script getter 0x825430D8 is folded into cCharacter.cpp, and reads this interface's flag.
        bool CanBePickedUpWhenAlive() const;
        bool RetIsOnFire() const;
        cGameBase *RetVehicleTarget();
        Equip::cEquipment *RetEquipmentOfType(unsigned int type);
        Equip::cEquipment *RetRealCurrentPrimaryEquipment();
        bool IsEquipmentTypeInInventory(unsigned int type);
        // RuffKing's signatures. The prototype form is CD2 0x8254F2F8 (outside the scaffolded files); the name form is
        // expanded by CD2's callers (AddDefaultEquipmentByName 0x8254E9D0, cCharacterEntityIF's AddEquipment
        // 0x823EC070), so it is inline here.
        Equip::cEquipment *AddEquipment(GOM::cObjectPrototype *pPrototype, bool bAutoEquip, bool bSetAmmo,
            unsigned int nAmmoCount, bool bInfiniteAmmo);
        Equip::cEquipment *AddEquipment(const char *sProtoName, bool bAutoEquip, bool bSetAmmo, unsigned int nAmmoCount,
            bool bInfiniteAmmo)
        {
            GOM::cObjectPrototype *pPrototype = GOM::FindPrototypeByName(sProtoName, Equip::cEquipment::ms_pcEquipmentClass);
            if (pPrototype)
                return AddEquipment(pPrototype, bAutoEquip, bSetAmmo, nAmmoCount, bInfiniteAmmo);
            return 0;
        }
        // CD2 script method "AddDefaultEquipmentByName" (0x8254E9D0).
        Equip::cEquipment *AddDefaultEquipmentByName(const char *sProtoName, bool bAutoEquip);
        // CD2 0x823E7778: shared character-interface override, outside the current source split.
        virtual bool IsAlive() const { return m_bAlive; }

        // CD2 table 0x82113C10 has 115 primary slots. Names are given only where CD2's call/data flow
        // and the reference declaration order agree; other own slots retain their numeric placeholders.
        virtual void vf68();
        virtual void vf69();
        virtual void vf70();
        virtual void vf71();
        virtual void vf72();
        virtual void vf73();
        virtual void vf74();
        virtual void vf75();
        virtual void vf76();
        virtual void vf77();
        virtual void vf78();
        virtual void vf79();
        virtual void vf80();
        virtual void vf81();
        virtual void vf82();
        virtual void vf83();
        virtual void vf84();
        virtual void vf85();
        virtual void vf86();
        virtual void vf87();
        virtual void vf88();
        virtual void vf89();
        virtual void vf90();
        virtual void vf91();
        virtual void ForceCharacterH2HContact();      // slot 92: RuffKing order; cPlayer 0x82720FC0 stores the tick count
        virtual void vf93();
        virtual bool HasRecentlyHadH2HContact();      // slot 94: RuffKing order; base 0x827E56A8 returns false
        virtual void vf95();
        virtual void vf96();
        virtual bool vf97();                          // slot 97: base 0x827E56A8 returns false; cPlayer 0x8271F160 returns a flag
        virtual void vf98();
        virtual void vf99();
        virtual bool ForceIntoVehicle(Vehicle::cVehicle *, unsigned int);
        virtual bool ForceOutOfVehicle();
        virtual bool ForceRappel();
        virtual bool ForceOntoTurret(Prop::cTurretBase *);
        virtual bool ForceDead();
        virtual void vf105();
        virtual void vf106();
        virtual float vf107();
        // RuffKing order: IsEnemy and IsFriend after ForceDead's group; CD2 0x8254F610/0x8254F668 test the expanded
        // RetRelationship against eEnemy and eFriend.
        virtual bool IsEnemy(cCharacterInterface *pCharacterInterface);
        virtual bool IsFriend(cCharacterInterface *pCharacterInterface);
        bool CanShareVehicle(cCharacterInterface *pCharacterInterface);
        virtual void vf110();
        virtual bool ShouldTriggerVocalEvent();
        virtual bool ShouldTriggerFootStepEvent();
        virtual bool ShouldTriggerBulletSoundEvent();
        virtual void vf114();

        // RuffKing's body (its assertion aside): the safe pointer's conversion. cChaseBehaviour::OnUpdateIdle
        // (0x824CEE70) keeps the safe pointer's address (+0x7C) and reads its object pointer at +0xC a second time.
        cCharacter *RetCharacter() const
        {
            return m_pCharacter;
        }

        bool IsInGodMode() const;    // RuffKing's; CD2 0x8252C048 (cCameraManager.cpp)
        unsigned char RetLODLevel() const;
        // RuffKing's name and signature; CD2 0x8254F870.
        bool IsFriendInCone(const Fun_Runtime::Vec3 &vecApex, const Fun_Runtime::Vec3 &vecEnd, float fAngle, cGameBase *pIgnore);
        float RetHealthFraction();
        // RuffKing's cCharacterInterface::RetHeadingDirection (CD2's body 0x823F0360 is folded into
        // src/AI/cCharacterEntityIF.cpp): the character's heading as a direction vector.
        Fun_Runtime::Vec3 RetHeadingDirection();
        // Descriptive accessor (ours) for RuffKing's faction index at 0xAC; Reaper::STATE_Attacked_Idle reads it.
        unsigned char RetGangIndex() const { return m_nGang; }
        // RuffKing's; CD2 expands it in IsEnemy and IsFriend, and the script method registration keeps a copy (0x8254F6C0).
        int RetRelationship(cCharacterInterface *pCharacterInterface)
        {
            return GangManager::cGangManager::RetGangManager()->m_vFactionInfo[m_nGang]->m_anGangRelationship[pCharacterInterface->m_nGang];
        }

        // CD2: cCharacterInterface's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x827FBD60
        virtual Fun_Runtime::RetVal Term(); // 6: 0x8254EE10
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // 18: 0x822A04C8
        virtual Fun_Runtime::Mtx *RetTransformPtr(); // 40: 0x822A8398
        virtual void ForcePosition(Fun_Runtime::Vec3 &Pos); // 41: 0x822C8B18
        virtual void Slot44(); // 44: 0x823E7650
        virtual void GetPosition(Fun_Runtime::Vec3 *pPos); // 45: 0x821DB348
        virtual Fun_Runtime::Vec3 RetPosition() const; // 46: 0x823E7780
        virtual const Fun_Runtime::Vec3 &RetLinearVelocityRef() const; // 47: 0x823E76B8
        virtual int RetUniqueID(); // CEventHandler 1: 0x82604E70
        virtual Fun_Runtime::Vec3 RetScriptPosition() const; // cSafeDeletable 3: 0x823E7660
    public:
        CD2_LAYOUT_CHECKS(cCharacterInterface,
            CD2_SIZE(cCharacterInterface, 0xC0)
            CD2_OFFSET(cCharacterInterface, m_pCharacter, 0x7C)
            CD2_OFFSET(cCharacterInterface, m_vecCentre, 0x90)
            CD2_OFFSET(cCharacterInterface, m_fLastFootStepSoundTime, 0xA0)
            CD2_OFFSET(cCharacterInterface, m_fLastVocalSoundTime, 0xA4)
            CD2_OFFSET(cCharacterInterface, m_fLastBulletSoundTime, 0xA8)
            CD2_OFFSET(cCharacterInterface, m_bCanShareVehicleWithPlayer, 0xAE)
            CD2_OFFSET(cCharacterInterface, m_bCanBePickedUpWhenAlive, 0xAF)
            CD2_OFFSET(cCharacterInterface, m_bAlive, 0xB0))
    };

    inline bool cCharacter::IsFriend(cCharacterInterface *pController) const
    {
        bool bFriend = false;
        if (m_pController)
            bFriend = m_pController->IsFriend(pController);
        return bFriend;
    }
}

#endif // CHARACTER_CCHARACTERINTERFACE_H

