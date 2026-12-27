// Hierarchy correction (2026-10-28): cScriptHost groups cSafeDeletable (+0)
// and cRegisteredClass (+0x14), with its own flag at +0x18. In cNonGameBase this
// complete base starts at +0x1C; its interfaces retain offsets +0x1C and +0x30.
// The independent-base interpretation in the historical notes below is superseded.
// cNonGameBase: base of every game object in Crackdown 2 (directly: VFX::cRopes, VEHICLE_CONTROL::cVehicleController,
// the AI behaviours; through cGameBase: the equipment and projectile classes). Its constructor (0x82653588) has 48
// callers in CD2.
// Bases and their order from the Burn PDB, whose offsets are closest to CD2's (RuffKing puts an ActionIO interface
// first). CD2's constructor stores the vptrs at 0, 0x18, 0x1C, 0x30 and 0x38, and each secondary vtable has its base's
// slot count:
//   0x00 RWS::CAttributeHandler        primary; 68 slots for cNonGameBase (11 CAttributeHandler, then 57 own)
//   0x18 RWS::CEventHandler            6 slots; overrides RetUniqueID (returns m_nUniqueID) and HandleEvents (empty)
//   0x1C Fun_Runtime::cSafeDeletable   6 slots; overrides slots 1 and 4 (RetName: "Unnamed Non-Game Object")
//   0x30 Fun_Runtime::cRegisteredClass RetClass, IsA
//   0x38 Network::cNetRoleObject       6 slots; overrides only the destructor
// Size 0x7C (VFX::cRopes' next base and cVehicleController's first field are at 0x7C).
// Own virtuals: slot 11 is RetClassName in every class seen; slot 18 is Init(GOM::cObjectPrototype *), which returns a
// RetVal: its body (0x826537D8) stores the argument as m_pPrototype. (RuffKing's later Init takes a GOM::cSpawner that
// carries the prototype.) Names below are RuffKing's unless a comment says they are ours.
// Fields: m_pPrototype at 0x44 (AI behaviours read it) and m_nUniqueID at 0x64 (RetUniqueID returns it).
#ifndef GOM_NON_GAME_BASE_H
#define GOM_NON_GAME_BASE_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "fun_runtime/class.h"
#include "fun_runtime/retval.h"
#include "fun_runtime/safedeletable.h"
#include "fun_runtime/scripthost.h"
#include "fun_runtime/mtx.h"
#include "network/netrole.h"
#include "gom/object_prototype.h"
#include "cd2/layout.h"

namespace Fun_Runtime { class Vec2; }
namespace GOM { class cSpawner; class cMemoryBlock; }
namespace AI { class Squad; }
namespace Kaim { class CEntity; }
namespace Activity { class cActivityVolume; class cSpawnPointBase; enum ePersistenceType; }

// RuffKing's values; cNonGameBase's constructor (0x82653588) starts each object at eGI_Default.
enum eGameImportance
{
    eGI_Critical = 0,
    eGI_High,
    eGI_Default,
    eGI_Low,
    eGI_Max,
};

class cNonGameBase : public RWS::CAttributeHandler, public RWS::CEventHandler, public Fun_Runtime::cScriptHost,
    public Network::cNetRoleObject
{
private:
    // The constructor (0x82653588) leaves +0x40 alone.
    unsigned int m_unk40;
protected:
    // The fields below carry RuffKing's names. RuffKing's ConstructCommon initialises them in this statement order:
    // prototype, preallocated block, owner, spawner, squad, flags, principal type, unique ID, importance, priority,
    // first child, next sibling, AV flags. CD2's constructor stores the same sequence at these offsets.
    GOM::cObjectPrototype *m_pPrototype;    // 0x44
    GOM::cMemoryBlock *m_pPreallocatedBlock; // 0x48
    // cGameBase::RetOwnerGameObject (0x82651AB8) reads it and tests its runtime class.
    cNonGameBase *m_pOwner;                 // 0x4C
    cNonGameBase *m_pFirstChild;            // 0x50
    cNonGameBase *m_pNextSibling;           // 0x54
    AI::Squad *m_pSquad;                    // 0x58
    // CD2 0x8245B634 reads the mission prop's spawn point here.
    Activity::cSpawnPointBase *m_pSpawner;  // 0x5C
    const Fun_Runtime::cClass *m_pPrincipalType; // 0x60
    int m_nUniqueID;                        // 0x64
private:
    // Not in RuffKing; the names are ours. The constructor sets -1, CONST_FLOAT_0, 0 and 4.
    int m_n68;                              // 0x68
protected:
    float m_fPriority;                      // 0x6C
private:
    float m_f70;                            // 0x70
protected:
    // One bit per activity volume the object is in, as m_nAVFlags, but only for the volumes whose flag byte has bit 1
    // set (SetInActivityVolume, 0x82653FC8). CD2's cHelicopter slot-57 getter (0x826BDC60) reads it. Name ours.
    unsigned char m_n74;                    // 0x74
private:
    // RuffKing's name: a bit per activity volume, set and cleared there by SetEnteredAV and SetExitedAV, here by
    // SetInActivityVolume.
    unsigned char m_nAVFlags;               // 0x75
protected:
    // Slot 51 (SetGameImportance, 0x823CBF38) stores the byte at +0x76 and slot 52 returns it.
    unsigned char m_nGameImportance;        // 0x76
    // The number of bits set in m_nAVFlags (counted at the end of SetInActivityVolume); slot 56 returns it. Name ours.
    unsigned char m_nAVCount;               // 0x77
private:
    // Not in RuffKing, whose cActivityManager::Persist tests flag 0x10 of m_nNGBFlags the other way round; CD2's tests
    // this byte. The constructor and Term set it. Name ours.
    bool m_bCanPersist;                     // 0x78
protected:
    // RuffKing's last byte (0xAA there); cLandVehicle's CanTurnOnPoliceLights (0x826C2B30) and
    // CanTurnOnExhaustFumes (0x826C2BB0) test bit 1 of the byte at 0x79 where RuffKing's test m_nNGBFlags & 2.
    unsigned char m_nNGBFlags;              // 0x79
private:
    // Not in RuffKing; the name is ours. The constructor clears it.
    unsigned char m_n7A;                    // 0x7A
    unsigned char m_pad7B[0x7C - 0x7B];
    // RuffKing's: the constructors' shared field initialisation (inline: CD2's constructor calls nothing).
    void ConstructCommon();
    // RuffKing's; CD2 expands it in SetOwner.
    void AddChild(cNonGameBase *pChildToAdd);
    // RuffKing's; CD2 0x82653D20, called by Term.
    void RemoveChild(cNonGameBase *pChildToRemove);

public:
        // RuffKing/Burn's accessor (Burn cNonGameBase.h: 0x824722D0); tests the game-object flag byte at +0x79.
        bool HasNGBFlags(unsigned char nFlags) const { return (m_nNGBFlags & nFlags) != 0; }
        // RuffKing's name (out of line there); CD2 0x823CF348, registered as the script method "IsInPhysicalState".
        bool IsInPhysicalState() const { return HasNGBFlags(1); }
        // RuffKing's name (out of line there); CD2's CanEnterRenderableState (0x822339E0) tests flag 2.
        bool IsInRenderableState() const { return HasNGBFlags(2); }
        cNonGameBase *RetOwner() const { return m_pOwner; }
        // RuffKing's.
        void SetUniqueID(int Id) { m_nUniqueID = Id; }
        // RuffKing's accessor; CD2 mission-prop callbacks read the spawn point at +0x5C.
        Activity::cSpawnPointBase *RetSpawner() const { return m_pSpawner; }
        // Descriptive accessor (ours) for RuffKing's m_pSquad at +0x58; CD2 reads it in FreakBase::IsSquadTargetCompulsory.
        AI::Squad *RetSquad() const { return m_pSquad; }
        // RuffKing's; CD2 0x8227F388 (cVehicle's OnAttachSatchelCharge, 0x826CE5C8, tail-calls it on the satchel).
        void SetOwner(cNonGameBase *pOwner);
        // CD2 0x82652EA0, registered as the script method "RetProtoTypeName"; RuffKing's body.
        const char *RetProtoTypeName() const;
        // CD2 0x82652EC8, registered as the script method "RetCentre" (the linker folded the characters' identical
        // slot-389 override into it).
        Fun_Runtime::Vec3 RetCentre() const;
        // Script methods, each a wrapper of the virtual of the same purpose. "RetLinearVelocity" (0x82652F08) carries
        // its script name, as "Teleport" (0x82652F90) does, which is declared beside its virtual below.
        Fun_Runtime::Vec3 RetLinearVelocity() const;
        // Registered as "ForcePosition" (0x82652F70) and "ForceTransform" (0x82652F80), whose by-value parameters
        // would make a call ambiguous beside the virtuals' references; the C++ names are ours.
        void ScriptForcePosition(Fun_Runtime::Vec3 Pos);
        void ScriptForceTransform(Fun_Runtime::Mtx mTransform);
        // CD2 0x82653F38, registered as the script method "IsInsideAnyActivityVolume".
        bool IsInsideAnyActivityVolume();
        // CD2 0x82653E88: hands the object to the activity manager's persistence manager. RuffKing's activity manager
        // has the body, under this name.
        void Persist(Activity::ePersistenceType nType);
        // CD2 0x82653FC8 (name ours): records that the object entered or left an activity volume.
        void SetInActivityVolume(const Activity::cActivityVolume *pVolume, bool bInVolume);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // Name and base from RuffKing (112 bytes there: no fields of its own). The constructor, RuffKing's body, is CD2
        // 0x82654118: it takes the instance ID from the packet and registers the prototype.
        class cNonGameBasePrototype : public GOM::cObjectPrototype
        {
        public:
            cNonGameBasePrototype(const RWS::CAttributePacket &packet);
            // RuffKing declares this destructor; Burn inlines it. CD2 0x82684630
            // restores this prototype's tables before the shared resource cleanup.
            virtual ~cNonGameBasePrototype() {}
            // CD2 0x823F5048: slot 1 of this prototype's table (0x8212CEE8); every game prototype inherits it.
            // It forwards to cObjectPrototype's attribute handler (0x82654A60), as RuffKing's override does. Inline:
            // cAiPlayerPrototype's handler (0x823EB318) calls 0x82654A60 where its source names this one.
            virtual void HandleAttributes(const RWS::CAttributePacket &packet) // 1: 0x823F5048
            {
                GOM::cObjectPrototype::HandleAttributes(packet);
            }
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &packet); // 5: 0x826541A8
        };

    static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcNonGameBaseClass; // CD2 0x82652FE0
    cNonGameBase();
    virtual ~cNonGameBase();
    virtual const Fun_Runtime::cClass &RetClass() const;
    virtual bool IsA(const Fun_Runtime::cClass &) const;
    virtual Fun_Runtime::RetVal Term();
    virtual int RetUniqueID();
    virtual void HandleEvents(RWS::CMsg &);
    virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
    virtual const char *RetName() const;

    // primary slots 11..67
    virtual const char *RetClassName() const;
    virtual void Destruct();
    // Slot 13: RuffKing's, a new overload of the attribute handler. cGrenade's override (0x8261E5D8) copies its
    // prototype's values into the instance. Both overloads are declared here because an earlier declaration of the
    // name would move the new slot ahead of slot 11.
    virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype);
    // Inline, as Burn declares it. CD2's out-of-line copy (0x827FBD60, slot 1 of the table the constructor stores)
    // only tail-calls CAttributeHandler's empty body (0x82580578), which qualified calls from derived classes
    // (cRopes::HandleAttributes) reach directly.
    virtual void HandleAttributes(const RWS::CAttributePacket &packet) { RWS::CAttributeHandler::HandleAttributes(packet); }
    // Slot 14: EnterPhysicalState (0x82653B30) calls it with the prototype; this class's returns false (0x827E56A8).
    virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype);
    // Slot 15: RuffKing's HandleRenderableResources: cGameBase's override (0x82323C98) is RuffKing's body (it walks the
    // prototype's resource handles at +0x70..+0x7C); this class's returns false (0x827E56A8).
    virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype);
    // Slots 16 to 18, three overloads (the compiler numbers a class's new overloads of one name last to first), then
    // slot 5's. They stay together: declaring Init before RetClassName would move the new slots ahead of slot 11.
    // Slot 18 starts the object from its prototype. Slot 17 (0x82653750) also places it. Slot 16 holds slot 5's body
    // (0x82653860), which reads no argument; its parameter is that of RuffKing's Init(GOM::cSpawner const *).
    virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *pPrototype);
    virtual bool Init(GOM::cObjectPrototype *pPrototype, const Fun_Runtime::Mtx &mTransform);
    virtual Fun_Runtime::RetVal Init(const GOM::cSpawner *pSpawnArgs);
    virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
    // Slot 19 (0x823CBE80); name ours.
    virtual bool HasPreallocatedBlock() { return m_pPreallocatedBlock != 0; }
    // Slot 20: cRenegadeOrb's override (0x82757610) and this class's (0x82653DB8) store the spawner at m_pSpawner and
    // link the object back into it, or clear both for a null spawner.
    virtual void SetSpawner(Activity::cSpawnPointBase *pSpawner);
    virtual void SetSquad(AI::Squad *pSquad);
    // Slots 22 to 26: RuffKing's order. cPlayer's slot 22 forwards to MainUpdate.
    virtual void PreTickUpdate(float fDeltaTime);
    virtual void TickUpdate(float fDeltaTime);
    virtual void PostTickUpdate(float fDeltaTime);
    virtual void PreRenderTick(float fDeltaTime);
    virtual void UpdateRenderMatrix();      // slot 26: a body copies its matrix into the render matrix (Prop/cProp.h)
    virtual void LeavePhysicalState();
    // Slot 28 (0x82653BF8), called on the owner with the child that leaves (0x82653BC8), passes the call up the chain
    // of owners. Name ours.
    virtual void LeaveChildPhysicalState(cNonGameBase *pChild);
    virtual bool CanEnterPhysicalState();
    virtual void Slot30();
    // Slot 31: RuffKing's EnterRenderableState(eResourcesType), a virtual of its own beside CAttributeHandler's
    // EnterRenderableState() (slot 8). CD2: cTrafficLight's override (0x82747898) is in slot 31 of its table, where
    // cTransVehicleDamageProp's holds the function that override tail-calls (0x822DC0B0).
    virtual bool EnterRenderableState(eResourcesType eResources);
    virtual void LeaveRenderableState();
    // Slot 33 (0x82653D00): slot 28's counterpart; cStaticEnvironment::LeaveRenderableState (0x828090C8) calls it on
    // the owner with itself. Name ours.
    virtual void LeaveChildRenderableState(cNonGameBase *pChild);
    // Slot 34 (0x822339E0), the counterpart of slot 29. Name ours.
    virtual bool CanEnterRenderableState() { return !IsInRenderableState() && !Slot55(); }
    virtual bool IsMovingEnoughForDeletion();
    // CD2 static-environment slot 36 (0x82808980) returns its resource-state byte.
    virtual unsigned char RetResourceState();
    // Slot 37 returns a result code: cNonGameBase's body (0x82653B00) returns Ret_OK, and cWeaponisedHelicopter's
    // (0x826E1D80) returns cHelicopter's. Name not recovered.
    virtual Fun_Runtime::RetVal Slot37();
    // Slot 38: RuffKing's cBody::Reinitialise has the body of CD2's cBody slot 38 (0x82683780). This class's
    // (0x82653AA0) passes the argument to ForceTransform.
    virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &mTransform);
    // Slot 39: RuffKing's cBody::TermForReuse has the body of CD2's cBody slot 39 (0x82683738).
    virtual Fun_Runtime::RetVal TermForReuse();
    // Slots 40 to 45 and 47 are cGameBase virtuals in RuffKing. Here a non-game object has no transform: slot 40
    // returns null and the others do nothing.
    virtual Fun_Runtime::Mtx *RetTransformPtr();
    virtual void ForcePosition(Fun_Runtime::Vec3 &Pos);
    virtual void Teleport(Fun_Runtime::Vec3 &Pos);
    // Not virtual: the script method "Teleport" (0x82652F90). An earlier declaration would move slot 42 ahead.
    void Teleport(Fun_Runtime::OldVec3 Pos);
    virtual void ForceTransform(const Fun_Runtime::Mtx &mTransform);
    virtual void Slot44();
    virtual void GetPosition(Fun_Runtime::Vec3 *pPos) { pPos->Zero(); }
    // CD2 primary slot 46 returns a position value. Its default body (0x823CBEA8) forwards to cScriptHost's separate
    // slot 3.
    virtual Fun_Runtime::Vec3 RetPosition() const;
    // Slot 47 (0x823CBEE8) returns the zero vector at 0x8383A850, which CD2 shares with OldVec3 users (oldvec3.h): its
    // type is still open, so this class's body is not written yet.
    // RuffKing's cGameBase calls it RetLinearVelocity, which in CD2 is the script method above; the suffix is ours.
    virtual const Fun_Runtime::Vec3 &RetLinearVelocityRef() const;
    // Slot 48 (0x823CBEF8), registered as the script method "RetSpeedSquared".
    virtual float RetSpeedSquared() const { return LengthSq(RetLinearVelocityRef()); }
    // Slot 49. The character-interface override at 0x823E7778 reads its reference-named alive flag.
    virtual bool IsAlive() const;
    virtual void GetActivityVolumeAttachMtx(Fun_Runtime::Mtx &mAttach);
    // Slots 51 and 52: RuffKing's SetGameImportance (inline there, as here) and a getter of the same field, which takes
    // and returns an eGameImportance there. CD2 registers the getter as a script method through the factory it uses for
    // RetUniqueID (0x826541B8), so it returns an int and is not const.
    virtual void SetGameImportance(int nGI) { m_nGameImportance = nGI; }
    virtual int RetGameImportance() { return m_nGameImportance; }
    virtual float RetPriority() const;
    // The SlotN labels from here on are one more than the CD2 slot number.
    virtual bool Slot55();
    virtual void Slot56();
    // Slots 56 to 59 read the activity volumes the object is in. CD2's cHelicopter overrides the first three
    // (0x826BDBF0/0x826BDC60/0x826BDC28). Names ours.
    virtual unsigned char RetAVCount() const { return m_nAVCount; }
    virtual bool Slot58() { return m_n74 > 0; }
    virtual bool IsInAnyActivityVolume() { return m_nAVCount > 0; }
    virtual bool IsInActivityVolume(const Activity::cActivityVolume *pVolume);
    virtual bool TestIsWithinRadius(Fun_Runtime::Vec2 vPos, float fRadiusSq);
    // Slot 61: RuffKing's IsAIEntityOwner (cProp's and cVehicle's shared override 0x8272C3E8 compares the entity with
    // the dynamic obstacle, as RuffKing's cVehicle::IsAIEntityOwner does).
    virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity);
    // Slot 62: RuffKing's IsManagedByActivityManager (a cGameBase virtual there). cEquipment's override (0x82605FD0)
    // returns !m_bMultiplayerPickup as RuffKing's does; the default (0x8288FB78) returns true.
    virtual bool IsManagedByActivityManager();
    virtual void Slot64();
    // Slot 64 (0x82653B10): the next of the IDs that count down.
    virtual void AutoAssignUniqueID();
    virtual void Slot66();
    virtual void Slot67();
    virtual void Slot68();

    // CD2: cNonGameBase's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
    // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
public:
    virtual bool EnterPhysicalState(); // 7: 0x82653B30
public:
    CD2_LAYOUT_CHECKS(cNonGameBase,
        CD2_SIZE(cNonGameBase, 0x7C)
        CD2_OFFSET(cNonGameBase, m_pPrototype, 0x44)
        CD2_OFFSET(cNonGameBase, m_pSpawner, 0x5C)
        CD2_OFFSET(cNonGameBase, m_pPreallocatedBlock, 0x48)
        CD2_OFFSET(cNonGameBase, m_pOwner, 0x4C)
        CD2_OFFSET(cNonGameBase, m_pFirstChild, 0x50)
        CD2_OFFSET(cNonGameBase, m_pNextSibling, 0x54)
        CD2_OFFSET(cNonGameBase, m_pSquad, 0x58)
        CD2_OFFSET(cNonGameBase, m_pPrincipalType, 0x60)
        CD2_OFFSET(cNonGameBase, m_nUniqueID, 0x64)
        CD2_OFFSET(cNonGameBase, m_n68, 0x68)
        CD2_OFFSET(cNonGameBase, m_fPriority, 0x6C)
        CD2_OFFSET(cNonGameBase, m_f70, 0x70)
        CD2_OFFSET(cNonGameBase, m_n74, 0x74)
        CD2_OFFSET(cNonGameBase, m_nAVFlags, 0x75)
        CD2_OFFSET(cNonGameBase, m_nGameImportance, 0x76)
        CD2_OFFSET(cNonGameBase, m_nAVCount, 0x77)
        CD2_OFFSET(cNonGameBase, m_bCanPersist, 0x78)
        CD2_OFFSET(cNonGameBase, m_nNGBFlags, 0x79)
        CD2_OFFSET(cNonGameBase, m_n7A, 0x7A))
};

#endif // GOM_NON_GAME_BASE_H
