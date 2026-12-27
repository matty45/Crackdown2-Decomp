#include "fun_runtime/class.h"
// STAND-IN: Burn/RuffKing base order; CD2 cBody debug interface starts at 0x120.
#ifndef CD2_GOM_GAME_BASE_H
#define CD2_GOM_GAME_BASE_H
#include "gom/non_game_base.h"
#include "rws/systemcommands.h"
#include "GameRenderer/cFrame.h"
#include "fun_runtime/mtx.h"
class hkCollidable;
class cReplicatedClass;
namespace Damage { class cDamage; }
namespace Fun_Runtime { struct tAABB; }
namespace GOM { class cPointOfInterest; }
namespace CHARACTER { class cCharacter; class cCharacterInterface; }
namespace PHYSICS { class cBody; class cCustomMaterial; }
// RuffKing's enum.
enum etHardLockType
{
    eHLT_Default = 0,
    eHLT_PrecisionAim,
};
__declspec(align(16)) class cGameBase : public RWS::CSystemCommands, public cNonGameBase
{
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        virtual bool IsAlive() const;
        // Name, base and size (224 bytes) from RuffKing. CD2's constructor (0x82652850) calls GOM::cObjectPrototype's;
        // cBodyPrototype's constructor (0x826845A8) calls it, and cPhantomBody::MakeNew (0x8268A368) allocates 0xF0
        // for a prototype that adds one word at 0xE0.
        class cGameBasePrototype : public cNonGameBase::cNonGameBasePrototype
        {
        public:
            cGameBasePrototype(const RWS::CAttributePacket &);

        private:
            unsigned char m_unmodelled70[0xE0 - 0x70];
            // CD2: cGameBasePrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x822844C8 (table 0x8212CCA4)
        };

        // CD2 0x82650268 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcGameBaseClass;
        // Inline: CD2's one copy (0x824CDC40) lies between two AI behaviour objects, not in cGameBase's own code.
        virtual const Fun_Runtime::cClass &RetClass() const { return *ms_pcGameBaseClass; }

public:
    // Reference name/signature; CD2 0x823C04A0 searches the supplied clump (or this object's clump).
    cFrame FindPartialNamedFrame(const char *sFrameName, GameRenderer::cLODClump *pClump);
    // RuffKing name; CD2 0x82651AB8 filters the +0x4C owner by runtime class.
    cGameBase *RetOwnerGameObject();
    // Reference setter, inlined by the CD2 water-phantom callbacks.
    void SetWaterZoneID(int id) { m_nWaterZoneID = id; }
    // RuffKing name; CD2 0x82651B18 returns the +0x4C owner when it is a character, otherwise null.
    const CHARACTER::cCharacter *RetOwnerCharacter() const;
    // CD2 script registration names the setter at 0x824C83F8; RuffKing names the member.
    void SetFullHealth(float);
    // CD2 0x82651688 (registered as the script method "SetHealth"): stores the value at m_fHealth (+0x110) and
    // refreshes the health state. RuffKing's cVehicle::SetupInitiallyDamaged calls it.
    void SetHealth(float);
    // RuffKing's three health members; CD2's script wrapper 0x8254E8E8 reads 0x110/0x114/0x118.
    // Inline: CD2 expands it in cCharacterInterface::RetHealthFraction (RuffKing's body).
    float RetHealthFraction() const
    {
        if (m_fFullHealthMultiplier * m_fFullHealth == 0.0f)
            return Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1;
        return m_fHealth / (m_fFullHealthMultiplier * m_fFullHealth);
    }
    // Inline: cBody's (0x826837D8) and cPhantomBody's (0x8268A578) destructors restore cGameBase's tables and then
    // call ~cNonGameBase directly.
    virtual ~cGameBase() {}
    // Called by cBody's overrides: Init(packet) 0x82323A98, Term 0x82650EB8, Reinitialise 0x82651008 and TermForReuse
    // 0x82650F80.
    // CD2 0x822C4BE0: cGameBase table 0x8212CA20 slot 1; cBody's override (0x826838B0) tail-calls it.
    virtual void HandleAttributes(const RWS::CAttributePacket &);
    virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
    virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // CD2 0x826508E0
    virtual Fun_Runtime::RetVal Term();
    virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &);
    virtual Fun_Runtime::RetVal TermForReuse();
    // Primary slots 68..140: cGameBase's own virtuals. CD2's cGameBase table (0x8212CA20, stored by the constructor
    // 0x82650610) has 141 slots. Names are not recovered yet; vfN is the slot index (the SlotN names cNonGameBase
    // uses drift by one from slot 32, so they are not reused here).
    // Reference TermClump: CD2 slot 70 (0x82651180) releases the clump at +0xF4 and clears it.
    virtual void vf68(); virtual void vf69(); virtual void TermClump(); virtual void vf71(); virtual void vf72(); virtual void vf73();
    virtual void Kill(CHARACTER::cCharacterInterface *pKiller); virtual void vf75();
    // Slot 76: RuffKing's TakeDamage: cGameBase's body (0x826512C0) takes the damage's amount (+0x54) off the health
    // at +0x110 and returns it, as RuffKing's does.
    virtual float TakeDamage(Damage::cDamage &Damage);
    virtual void vf77(); virtual void vf78(); virtual void vf79();
    virtual void vf80(); virtual void vf81(); virtual void vf82(); virtual void vf83(); virtual void vf84();
    // Slots 85..93: RuffKing's damage effects, in its order: cProp's and cEquipment's overrides of 86, 87, 91 and 92
    // do what RuffKing's of those names do, and the acid bomblet and the SUV override 92 and 85, as theirs do.
    virtual void ApplyCollisionDamageEffect(Damage::cDamage &);
    virtual void ApplyFirearmsDamageEffect(Damage::cDamage &);
    virtual void ApplyFightingDamageEffect(Damage::cDamage &);
    virtual void ApplyWaterDamageEffect(Damage::cDamage &);
    virtual void ApplyFallDamageEffect(Damage::cDamage &);
    virtual void ApplyFireDamageEffect(Damage::cDamage &);
    virtual void ApplyUVLightDamageEffect(Damage::cDamage &);
    virtual void ApplyBlastDamageEffect(Damage::cDamage &, bool bExplosive);
    virtual void ApplyAcidDamageEffect(Damage::cDamage &);
    virtual void vf94(); virtual void vf95();
    // Slot 96: RuffKing's CalcHitMaterial (a cBody virtual there); cGameBase's body (0x827E56A8) returns false and
    // cVehicle's (0x826D1748) asks its damage morph manager, as RuffKing's cVehicle::CalcHitMaterial does.
    virtual bool CalcHitMaterial(Fun_Runtime::Vec3 &HitPos, PHYSICS::cCustomMaterial *pMaterial); virtual void vf97();
    // CD2 slot 98 (0x82651D68) copies IdentityMtx into the output, as RuffKing
    // cGameBase::GetAimMatrix (0x8274B830) does. Other vf98 declarations in the
    // non-game behaviour hierarchy belong to a separate interface.
    virtual void GetAimMatrix(Fun_Runtime::Mtx &);
    // RuffKing's next two (inline there): CD2 slot 99 (0x82451500) copies m_Transform out, slot 100 (0x82451458)
    // returns its address.
    virtual void GetTransform(Fun_Runtime::Mtx *pMatrix);
    virtual const Fun_Runtime::Mtx &RetTransform() const;
    // Slots 101..121: RuffKing's cGameBase virtuals after RetTransform, in its order (its RetLinearVelocity aside, which CD2
    // has as slot 47). The code agrees: 101 copies the centre at +0x2A0, 108 stores the zero vector over both
    // velocities, 110..113 copy, set and return them, cDynamicBody's 114 (0x82685C48) reads the rigid body's motion back,
    // its 115 (0x8229DA48) hands the vector to slot 228, and its 120 (0x82271ED0) returns the rigid body's collidable.
    virtual void GetCenterPosition(Fun_Runtime::Vec3 *pCenter) const;
    virtual void GetCenterOfMass(Fun_Runtime::Vec3 *pCenter) const;
    virtual void GetLocalAABB(Fun_Runtime::tAABB &OABB) const;
    virtual void GetWorldAABB(Fun_Runtime::tAABB &AABB) const;
    virtual void GetAILocalAABB(Fun_Runtime::tAABB &OABB);
    virtual void GetAICenterPosition(Fun_Runtime::Vec3 *pCenter);
    virtual float RetMass() const;
    virtual void ZeroVelocities();
    virtual void ForceLinearVelocity(Fun_Runtime::OldVec3 const &);
    virtual void GetLinearVelocity(Fun_Runtime::Vec3 *pLinVel);
    virtual void ForceAngularVelocity(Fun_Runtime::Vec3 const &AngVel);
    virtual void GetAngularVelocity(Fun_Runtime::Vec3 *pAngVel);
    virtual Fun_Runtime::Vec3 const &RetAngularVelocity() const;
    virtual void UpdateSimDetails();
    virtual void ApplyLinearImpulse(Fun_Runtime::Vec3 const &);
    virtual void vf116(); // RuffKing's ApplyForce by its place; its signature here is not confirmed.
    virtual void ApplyPointImpulse(Fun_Runtime::Vec3 const &vImpulse, Fun_Runtime::Vec3 const &vPoint);
    virtual float RetHeight() const;
    virtual float RetRadius() const;
    virtual hkCollidable const *RetPtrCollidable() const;
    virtual const bool HasCollidable() const;
    // Slots 122..127: RuffKing's point-of-interest virtuals, in its order.
    virtual GOM::cPointOfInterest *RetPointOfInterest(int nPoint);
    virtual unsigned char RetNumPointsOfInterest();
    virtual bool IsPointOfInterestVisible(int nPoint, Fun_Runtime::Mtx const &ViewPoint, PHYSICS::cBody const *pIgnoreObject);
    virtual char RetPointOfInterestTier(int nPoint);
    virtual bool IsUsingTieredPointsOfInterest();
    virtual void SetUpPointsOfInterest();
    // Slots 128..134 and 138..140: RuffKing's names, in its order. CD2's bodies agree: 132 returns 0.0f (0x82457958),
    // 131 and 133 test the game mode and its opposite (0x822FBB98, 0x822F0B70), cNetDynamicBody's 134 (0x82457A38) returns
    // its cReplicatedClass base, 138 (0x82650AC8) steps m_fCurrentAlpha to m_fTargetAlpha and 140 sets the alpha of the
    // effects a class owns (cGrenade's 0x8261C148).
    virtual float RetApparentSize(Fun_Runtime::Vec3 const &ViewPoint) const;
    virtual bool ShouldDisplayHealthBar();
    virtual void EventTargeted(CHARACTER::cCharacter *pTargeter);
    virtual etHardLockType RetHardLockType() const;
    virtual float RetHardLockTargetDelay() const;
    virtual bool CanPrecisionAimSubTarget();
    virtual cReplicatedClass *RetReplicatedClass();
    virtual void vf135(); virtual void vf136(); virtual void vf137();
    virtual void UpdateCameraAlphaFading(float dt);
    virtual float RetAlphaForCurrentPos();
    virtual void SetAttachedVFXAlpha(float fAlpha);
private:
    unsigned char m_unknown7C[0x80 - 0x7C];
    // Reference name; CD2 cWaterZonePhantom::OnGameObjectEnter stores the zone ID at +0x80.
    int m_nWaterZoneID;
    unsigned char m_unknown84[0x90 - 0x84];
public:
    // RuffKing's name and type (protected there); cPhantomBody's UpdateRenderMatrix (0x8268AA80) copies it into the clump.
    Fun_Runtime::Mtx m_Transform;
private:
    unsigned char m_unknownD0[0xF1 - 0xD0];
protected:
    // RuffKing's name (protected there): RuffKing's cTurretBase::TakeDamage tests it after the motion type, as CD2's
    // (0x82748BB8) tests the byte at +0xF1.
    bool m_bRequestingDeath;
private:
    unsigned char m_unknownF2[0xF4 - 0xF2];
public:
    // RuffKing's name and type (public there too); CD2's TermClump (slot 70, 0x82651180) releases it, and cVehicle's
    // Show (0x826CFE90) sets its visibility.
    GameRenderer::cLODClump *m_pClump;
protected:
    // RuffKing names; his 0x110/0x114 are 0x18 lower in CD2 like the health triple below (m_fHealth 0x128 -> 0x110).
    // CD2's cAcidBomblet::FadeInOut (0x82618F30) stores the fraction at 0xFC.
    float m_fTargetAlpha;               // 0xF8
    float m_fCurrentAlpha;              // 0xFC
    // Descriptive name ours: cEquipment::SetMarkedForDeletion (0x82604E78) stores bDelete here (1 marked, 0 cleared).
    bool m_bDeleteRequested;            // 0x100
private:
    unsigned char m_unknown101[0x108 - 0x101];
    // Descriptive name ours: CD2 TickUpdate (0x82808DC8) increments this word when m_nNGBFlags bit 0 is set.
    unsigned int m_nTickCount;
    unsigned char m_unknown10C[4];
protected:
    // RuffKing's three health members (see RetHealthFraction); cVehicle::SetupInitiallyDamaged and cProp's copy
    // read them from their subclasses.
    float m_fHealth;
    float m_fFullHealth;
    float m_fFullHealthMultiplier;
private:
    unsigned char m_unknown11C[0x120 - 0x11C];
    // CD2: cGameBase's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
    // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
public:
    virtual char const * RetClassName() const; // 11: 0x82451430
    virtual void HandleAttributes(GOM::cObjectPrototype *pPrototype); // 13: 0x826511F8
    virtual bool HandlePhysicalResources(GOM::cObjectPrototype *pPrototype); // 14: 0x8288FB78
    virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x82323C98
    virtual bool Init(GOM::cObjectPrototype *pPrototype, const Fun_Runtime::Mtx &mTransform); // 17: 0x82650838
    virtual void TickUpdate(float fDeltaTime); // 23: 0x82808DC8
    virtual void Slot30(); // 30: 0x82651DB0
    virtual void LeaveRenderableState(); // 32: 0x822A12E0
    virtual Fun_Runtime::Mtx *RetTransformPtr(); // 40: 0x82451458
    virtual void ForcePosition(Fun_Runtime::Vec3 &Pos); // 41: 0x82651950
    virtual void Teleport(Fun_Runtime::Vec3 &Pos); // 42: 0x82651970
    virtual void ForceTransform(const Fun_Runtime::Mtx &mTransform); // 43: 0x82651910
    virtual void Slot44(); // 44: 0x8288FB78
    virtual void GetPosition(Fun_Runtime::Vec3 *pPos); // 45: 0x82451460
    virtual const Fun_Runtime::Vec3 &RetLinearVelocityRef() const; // 47: 0x82564710
    virtual void GetActivityVolumeAttachMtx(Fun_Runtime::Mtx &mAttach); // 50: 0x82451500
    virtual int RetUniqueID(); // CEventHandler 1: 0x82604E70
    virtual bool IsA(Fun_Runtime::cClass const &) const; // cRegisteredClass 1: 0x824CDC50
    virtual Fun_Runtime::cScriptTypeRegistration const * RetScriptTypeRegistration() const; // cSafeDeletable 1: 0x82451440
    virtual Fun_Runtime::Vec3 RetScriptPosition() const; // cSafeDeletable 3: 0x82451478
    virtual char const * RetName() const; // cSafeDeletable 4: 0x82451538
private:
    CD2_LAYOUT_CHECKS(cGameBase,
        CD2_SIZE(cGameBase, 0x120)
        CD2_OFFSET(cGameBase, m_nWaterZoneID, 0x80)
        CD2_OFFSET(cGameBase, m_Transform, 0x90)
        CD2_OFFSET(cGameBase, m_pClump, 0xF4)
        CD2_OFFSET(cGameBase, m_fTargetAlpha, 0xF8)
        CD2_OFFSET(cGameBase, m_fCurrentAlpha, 0xFC)
        CD2_OFFSET(cGameBase, m_bDeleteRequested, 0x100)
        CD2_OFFSET(cGameBase, m_nTickCount, 0x108)
        CD2_OFFSET(cGameBase, m_fHealth, 0x110)
        CD2_OFFSET(cGameBase, m_fFullHealth, 0x114)
        CD2_OFFSET(cGameBase, m_fFullHealthMultiplier, 0x118))
};
#endif

