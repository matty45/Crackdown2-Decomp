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
// Own virtuals: slot 11 is RetClassName in every class seen; slot 18 is Init(const GOM::cSpawner *), which returns a
// RetVal (the helicopter controller's override, matching RuffKing's cHelicopterController::Init). The rest are unnamed.
// Fields: m_pPrototype at 0x44 (AI behaviours read it) and m_nUniqueID at 0x64 (RetUniqueID returns it).
#ifndef GOM_NON_GAME_BASE_H
#define GOM_NON_GAME_BASE_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "fun_runtime/class.h"
#include "fun_runtime/retval.h"
#include "fun_runtime/safedeletable.h"
#include "fun_runtime/scripthost.h"
#include "network/netrole.h"
#include "gom/object_prototype.h"
#include "cd2/layout.h"

namespace GOM { class cSpawner; class cMemoryBlock; }
namespace AI { class Squad; }
namespace Kaim { class CEntity; }
namespace Activity { class cSpawnPointBase; }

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
    // CD2's cHelicopter slot-57 getter (0x826BDC60) reads +0x74, so it is reachable from derived classes.
    unsigned char m_n74;                    // 0x74
private:
    unsigned char m_n75;                    // 0x75
protected:
    // Slot 51 (SetGameImportance, 0x823CBF38) stores the byte at +0x76 and slot 52 returns it; slot 56 (0x823CBF58)
    // returns the byte at +0x77, as RuffKing's RetAVFlags returns m_nAVFlags.
    unsigned char m_nGameImportance;        // 0x76
    bool m_nAVFlags;                        // 0x77 (CD2's cHelicopter slot-56 getter returns it without conversion)
private:
    // Not in RuffKing; the name is ours. The constructor sets 1.
    unsigned char m_n78;                    // 0x78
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

public:
        // RuffKing/Burn's accessor (Burn cNonGameBase.h: 0x824722D0); tests the game-object flag byte at +0x79.
        bool HasNGBFlags(unsigned char nFlags) const { return (m_nNGBFlags & nFlags) != 0; }
        cNonGameBase *RetOwner() const { return m_pOwner; }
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
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // Name and base from RuffKing (112 bytes there: no fields of its own). Squad::MakeNew (0x824D81A0) inlines the
        // constructor of a prototype derived from it straight over GOM::cObjectPrototype's, so this one is inline too.
        class cNonGameBasePrototype : public GOM::cObjectPrototype
        {
        public:
            __forceinline cNonGameBasePrototype(const RWS::CAttributePacket &packet) : GOM::cObjectPrototype(packet) {}
            // RuffKing declares this destructor; Burn inlines it. CD2 0x82684630
            // restores this prototype's tables before the shared resource cleanup.
            virtual ~cNonGameBasePrototype() {}
            // CD2 0x823F5048: slot 1 of this prototype's table (0x8212CEE8); every game prototype inherits it.
            // It forwards to cObjectPrototype's attribute handler (0x82654A60), as RuffKing's override does.
            virtual void HandleAttributes(const RWS::CAttributePacket &packet); // 1: 0x823F5048
        };

    static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcNonGameBaseClass; // CD2 0x82652FE0
    cNonGameBase();
    virtual ~cNonGameBase();
    virtual const Fun_Runtime::cClass &RetClass() const;
    virtual bool IsA(const Fun_Runtime::cClass &) const;
    // Inline, as Burn declares it. CD2's out-of-line copy (0x827FBD60, slot 1 of the table the constructor stores)
    // only tail-calls CAttributeHandler's empty body (0x82580578), which qualified calls from derived classes
    // (cRopes::HandleAttributes) reach directly.
    virtual void HandleAttributes(const RWS::CAttributePacket &packet) { RWS::CAttributeHandler::HandleAttributes(packet); }
    virtual Fun_Runtime::RetVal Term();
    virtual int RetUniqueID();
    virtual void HandleEvents(RWS::CMsg &);
    virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
    virtual const char *RetName() const;

    // primary slots 11..67
    virtual const char *RetClassName() const;
    virtual void Slot12();
    virtual void Slot13();
    virtual void Slot14();
    // Slot 15: RuffKing's HandleRenderableResources: cGameBase's override (0x82323C98) is RuffKing's body (it walks the
    // prototype's resource handles at +0x70..+0x7C); this class's returns false (0x827E56A8).
    virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype);
    virtual void Slot16();
    virtual void Slot17();
    virtual Fun_Runtime::RetVal Init(const GOM::cSpawner *);
    // Keep this inherited overload beside Init(cSpawner*): declaring it before
    // RetClassName moves the compiler's new Init slot ahead of slot 11.
    // CD2's non-game table holds 0x82653860, rather than CAttributeHandler's
    // 0x823D9718.
    virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
    virtual void Slot19();
    // Slot 20: RuffKing's SetSpawner: cRenegadeOrb's override (0x82757610) stores the spawner at m_pSpawner (+0x5C) and
    // links itself back into it, or clears both for a null spawner.
    virtual void SetSpawner(Activity::cSpawnPointBase *pSpawner);
    virtual void Slot21();
    virtual void Slot22();
    virtual void TickUpdate(float fDeltaTime);
    virtual void Slot24();
    virtual void Slot25();
    virtual void UpdateRenderMatrix();      // slot 26: a body copies its matrix into the render matrix (Prop/cProp.h)
    virtual void LeavePhysicalState();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    // Slot 31: RuffKing's EnterRenderableState(eResourcesType), a virtual of its own beside CAttributeHandler's
    // EnterRenderableState() (slot 8). CD2: cTrafficLight's override (0x82747898) is in slot 31 of its table, where
    // cTransVehicleDamageProp's holds the function that override tail-calls (0x822DC0B0).
    virtual bool EnterRenderableState(eResourcesType eResources);
    virtual void LeaveRenderableState();
    // CD2 0x828090C8 (cStaticEnvironment::LeaveRenderableState) calls slot 33 on the owner with the child as an
    // argument, so the placeholder slot takes a cNonGameBase pointer.
    virtual void Slot33(cNonGameBase *pChild);
    virtual void Slot34();
    virtual void Slot35();
    // Reference name; CD2 static-environment slot 36 (0x82808980) returns its resource-state byte.
    virtual unsigned char RetResourceState();
    // Slot 37 returns a result code: cNonGameBase's body (0x82653B00) returns Ret_OK, and cWeaponisedHelicopter's
    // (0x826E1D80) returns cHelicopter's. Name not recovered.
    virtual Fun_Runtime::RetVal Slot37();
    // Slot 38: RuffKing's cBody::Reinitialise has the body of CD2's cBody slot 38 (0x82683780).
    virtual Fun_Runtime::RetVal Reinitialise(const GOM::cSpawner *);
    // Slot 39: RuffKing's cBody::TermForReuse has the body of CD2's cBody slot 39 (0x82683738).
    virtual Fun_Runtime::RetVal TermForReuse();
    virtual void Slot40();
    virtual void Slot41();
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    // Reference name/signature; CD2 primary slot 46 returns a position value.
    // Its default body (0x823CBEA8) forwards to cScriptHost's separate slot 3.
    virtual Fun_Runtime::Vec3 RetPosition() const;
    virtual void Slot47();
    virtual void Slot48();
    // Slot 49 (the SlotN labels from 33 to 48 are the CD2 slot numbers).
    // The character-interface override at 0x823E7778 reads its reference-named alive flag.
    virtual bool IsAlive() const;
    virtual void Slot51();
    // Slots 51 and 52: RuffKing's SetGameImportance (inline there, as here) and a getter of the same field.
    virtual void SetGameImportance(eGameImportance nGI) { m_nGameImportance = nGI; }
    virtual eGameImportance RetGameImportance() const;
    virtual void Slot54();
    virtual void Slot55();
    virtual void Slot56();
    // CD2's cHelicopter overrides these three slots (0x826BDBF0/0x826BDC60/0x826BDC28) and returns a
    // normalized flag, so the base slots return bool.
    virtual bool Slot57();
    virtual bool Slot58();
    virtual bool Slot59();
    virtual void Slot60();
    virtual void Slot61();
    // Slot 61: RuffKing's IsAIEntityOwner (cProp's and cVehicle's shared override 0x8272C3E8 compares the entity with
    // the dynamic obstacle, as RuffKing's cVehicle::IsAIEntityOwner does).
    virtual bool IsAIEntityOwner(Kaim::CEntity *pEntity);
    // Slot 62: RuffKing's IsManagedByActivityManager (a cGameBase virtual there). cEquipment's override (0x82605FD0)
    // returns !m_bMultiplayerPickup as RuffKing's does; the default (0x8288FB78) returns true.
    virtual bool IsManagedByActivityManager();
    virtual void Slot64();
    virtual void Slot65();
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
        CD2_OFFSET(cNonGameBase, m_n75, 0x75)
        CD2_OFFSET(cNonGameBase, m_nGameImportance, 0x76)
        CD2_OFFSET(cNonGameBase, m_nAVFlags, 0x77)
        CD2_OFFSET(cNonGameBase, m_n78, 0x78)
        CD2_OFFSET(cNonGameBase, m_nNGBFlags, 0x79)
        CD2_OFFSET(cNonGameBase, m_n7A, 0x7A))
};

#endif // GOM_NON_GAME_BASE_H
