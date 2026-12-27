#include "fun_runtime/class.h"
// STAND-IN: RuffKing hierarchy; CD2 subobjects at 0, 0x420 and 0x510; cProp interfaces start at 0x7A0.
#ifndef CD2_PHYSICS_CNETDYNAMICBODY_H
#define CD2_PHYSICS_CNETDYNAMICBODY_H
#include "PHYSICS/cDynamicBody.h"
#include "Network/cPositionalProxy.h"
#include "Network/cReplicatedClass.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/quat.h"
#include "gom/manager.h"
namespace PHYSICS
{
    class cNetDynamicBody : public cDynamicBody, public cPositionalProxy, public cReplicatedClass
    {
    public:
        // RuffKing's ownership arbitration result and its non-virtual arbiter (CD2 0x826881E8, which cVehicle's
        // ArbitrateOwnership 0x826DEF78 falls back to).
        enum eArbitrationResult
        {
            eAR_ThisNodeWon = 0,
            eAR_ThisNodeLost,
        };
        eArbitrationResult ArbitrateOwnership(unsigned char nNodeID, unsigned int TimeStamp);
        // CD2 initializer 0x82FDFC60 calls this class's descriptor factory.
        static const Fun_Runtime::cClass *ms_pcNetDynamicBodyClass;
        // CD2 0x82687E38 creates the named runtime descriptor.
        static Fun_Runtime::cClass &StaticCreateClass();
        virtual ~cNetDynamicBody();
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2's replication table (0x82132408) keeps cReplicatedClass's pure IsSequential and IsOwnedLocally
        // (_purecall at slots 6 and 14); cVehicle, cProp, cEquipment and cCharacter override both.
        virtual void SetPingedFieldStatesForNode(unsigned char);
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const;
        virtual unsigned int GetMaxReplicatedFields() const;
        virtual void ReplicateInitialFields(); // cReplicatedClass 8: 0x826886C0
        virtual void ReplicateFields(); // cReplicatedClass 9: 0x82688780
        virtual void SkipDefaultReplicatedFields(); // cReplicatedClass 11: 0x82688540
        // CD2 FreakBase::STATE_Exit_PostSpawn (0x824AEF28) clears m_bOwnerShipLocked directly; the accessor name is ours.
        void SetOwnerShipLocked(bool bLocked) { m_bOwnerShipLocked = bLocked; }
        // Primary overrides: the slots where CD2's cNetDynamicBody table (0x82131E80) differs from cDynamicBody's
        // (0x8200D058); names and signatures are the bases'.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *);               // 18: 0x826880A0
        virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &);       // 38: 0x82688148
        virtual Fun_Runtime::RetVal TermForReuse();                            // 39: 0x82688198
        virtual void Slot64();                                                 // 63: 0x82689C78
        virtual float TakeDamage(Damage::cDamage &Damage);                    // 76: 0x822D0950
        virtual cReplicatedClass *RetReplicatedClass();                                                  // 134: 0x82457A38
        virtual void EventCollision(PHYSICS::cBody *pOtherBody, const hkContactPoint *pContactPoint);                                                  // 158: 0x82689BF0
        virtual void SetCarriedByCharacter(CHARACTER::cCharacter *pCarrying);                                                  // 254: 0x822C5A30
        virtual void UpdateActivator();                                                  // 299: 0x822CA060
        virtual void UpdateCarryingCharacter();                                                  // 301: 0x822C9FF0
        // Primary slots 304..313: cNetDynamicBody's own virtuals. CD2's cNetDynamicBody table (0x82131E80, stored by
        // the constructor 0x82687ED0) has 314 slots. Names and signatures are RuffKing's (its 12 own virtuals in this
        // order, without OnContingencyDepenetration and OnInitReplication): cVehicle's EndInterpolationOptional and
        // UpdateNetworkInterpolation bodies (0x826DAA40, 0x826DC888) are RuffKing's.
        virtual void EndInterpolationOptional();
        // CD2 0x82689CE8. Inline: cAgencySquadChopper's override (0x826F5E68) expands it, which /Ob1 does only for an
        // inline function; the linker kept cNetDynamicBody.obj's copy.
        virtual void ProcessDynamicObjectTerm(unsigned char nNodeID, bool bForceDelete)
        {
            if (bForceDelete)
            {
                GOM::DeleteGameObject(this);
                return;
            }
            m_bProxyOwnerShipLockedStatus = false;
            m_bFlagForOwnershipChange = true;
        }
        virtual void UpdateNetworkInterpolation(float dt, bool bEnableNewInterp); virtual void ActivateNetworkInterpolation(const Fun_Runtime::Vec3 &vTargetInterpolationPosition, const Fun_Runtime::Quat &qTargetInterpolationOrientation, bool bEnableNewInterp); virtual bool GetReplicatedPhysicalState(); virtual void SetDeletingReason(char);
        virtual char GetDeletingReason(); virtual void SetUpForReplication(unsigned int nID); virtual void ProxyFixupActivator(); virtual void ProxyFixupCarryingCharacter();
    private:
        unsigned char m_unknown740[0x770 - 0x740];
    protected:
        // RuffKing's name, 0x20 bytes below its offset as the fields around it; cVehicle's EndInterpolationOptional
        // (0x826DAA40) clears it.
        bool m_bNetworkInterpolationActive;     // 0x770
    private:
        unsigned char m_unknown771[0x790 - 0x771];
    protected:
        // RuffKing names (+0x7B0..+0x7B3 there, 0x20 above CD2); harpoon replication gate 0x82628228 reads/clears
        // CD2 +0x790, and cAgencySquadChopper::ProcessDynamicObjectTerm (0x826F5E68) writes +0x790 and +0x792.
        bool m_bFlagForOwnershipChange;         // 0x790
        bool m_bOwnerShipLocked;                // 0x791
        bool m_bProxyOwnerShipLockedStatus;     // 0x792
        bool m_bIsAuthorityInPhysicalState;     // 0x793
    private:
        unsigned char m_unknown794[0x7A0 - 0x794];
        CD2_LAYOUT_CHECKS(cNetDynamicBody,
            CD2_SIZE(cNetDynamicBody, 0x7A0)
            CD2_OFFSET(cNetDynamicBody, m_bNetworkInterpolationActive, 0x770)
            CD2_OFFSET(cNetDynamicBody, m_bFlagForOwnershipChange, 0x790)
            CD2_OFFSET(cNetDynamicBody, m_bOwnerShipLocked, 0x791)
            CD2_OFFSET(cNetDynamicBody, m_bProxyOwnerShipLockedStatus, 0x792)
            CD2_OFFSET(cNetDynamicBody, m_bIsAuthorityInPhysicalState, 0x793))
    };
}
#endif
