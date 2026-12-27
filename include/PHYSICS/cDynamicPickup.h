// STAND-IN. Reference cPickup.h gives cPickup and cReplicatedClass as the bases. CD2 constructor 0x8270ACC8 calls
// cPickup first and constructs replication at +0x150 (0x230 bytes). Descriptor 0x8270A670 registers cDynamicPickup
// with size 0x3B0. Its fields are RuffKing's, 0x10 above RuffKing's offsets (as its replication base is 0x10 larger):
// CanPickupNow (0x827092E8) tests the timer at +0x394 where RuffKing's (0x82812018) tests +0x384. CD2's trailing
// layout is Burn's: m_nPickupState/m_bEnablePositionReplication then m_pNode/m_pSpawnPoint/m_pGameMode (constructor
// 0x8270ACC8 initialises 0x398/0x399 and the two pointers at 0x3A0/0x3A4; 0x39C is m_pNode, set by the manager).
#pragma once
#include "PHYSICS/cPickup.h"
#include "network/cReplicatedClass.h"
#include "fun_runtime/vec3.h"
#include "GameManagement/cGameMode.h"
namespace Fun_Runtime { template <class T> class cQNode; }
namespace GameManagement { class cNetGamePickupSpawnPoint; }
namespace PHYSICS
{
    class cDynamicPickup : public cPickup, public cReplicatedClass
    {
    public:
        cDynamicPickup();                                                  // CD2 0x8270ACC8
        virtual ~cDynamicPickup();
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 initializer 0x82FF0728 stores this pointer at 0x83849534.
        static const Fun_Runtime::cClass *ms_pcDynamicPickupClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2's table 0x82139748 holds its own bodies in slots 6 (0x8270AEA8) and 69 (0x827092E8).
        virtual Fun_Runtime::RetVal Term();
        // RuffKing's inline; CD2's out-of-line copy is 0x827092E8, in this object's text.
        virtual bool CanPickupNow();
        // CD2 slot 76 (0x8270B210): RuffKing's MakeAuthority.
        virtual void MakeAuthority();

        // The replication interface's slots that CD2's table 0x821398D0 fills with these bodies.
        virtual bool IsSequential() const { return true; }                 // 6: shared return-true 0x8288FB78
        virtual bool IsOwnedLocally();                                     // 14: 0x82709310
        virtual void CalculateLOD(int);                                    // 3: 0x82709328
        virtual void SetPingedFieldStatesForNode(unsigned char) {}         // 20: shared empty 0x82580578
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const // 22: 0x8288AAD0
        {
            return SNetworkHeader::eNDT_DynamicPickup;
        }
        virtual unsigned int GetMaxReplicatedFields() const { return 2; }  // 23: 0x8288F780
        // 4: the base's 0x827E56A8 returns false; CD2's table slot holds 0x8288FB78 (return true).
        virtual bool CanSendTermPacketOnNotRelevant() const { return true; }
        // 16: the base's own body is 0x82882258; CD2's cDynamicPickup slot holds 0x825ECFA8 (return 15).
        virtual unsigned int GetNumObjectIDBits() const { return 15; }
        // 10/12/13: CD2's own replication bodies in this object's text.
        virtual void ReplicateHeaderData();                                // 10: 0x8270AF18
        virtual void ReplicateFieldsRead();                                // 12: 0x8270B138
        virtual void ReplicateFieldsWrite();                               // 13: 0x8270B0B0
        virtual void ReplicateInitialFields();                             // 8:  0x8270B010

        enum eReplicatedPickupFields
        {
            eRP_Position = 0,
            eRP_PickupState,
            eRP_Max,
        };

        // Names ours, after RuffKing's fields.
        unsigned char RetPickupState() const { return m_nPickupState; }
        void SetPickupState(unsigned char nState) { m_nPickupState = nState; }
        Fun_Runtime::cQNode<cDynamicPickup> *RetNode() const { return m_pNode; }
        unsigned int RetNodeID() const { return m_nNodeID; }

        // RuffKing's name; CD2 0x8270A708.
        void UpdatePosition();

        // Public in RuffKing: the pickup manager sets them (0x8270C1D0).
        Fun_Runtime::Vec3 m_vVelocity;                                     // 0x380
        bool m_bMotionActive;                                              // 0x390
        float m_fCantPickupTimer;                                          // 0x394
        unsigned char m_nPickupState;                                      // 0x398 (replicated field 1)
        bool m_bEnablePositionReplication;                                 // 0x399
        Fun_Runtime::cQNode<cDynamicPickup> *m_pNode;                      // 0x39C
        GameManagement::cNetGamePickupSpawnPoint *m_pSpawnPoint;           // 0x3A0
        GameManagement::cGameMode *m_pGameMode;                            // 0x3A4

        // RuffKing's class ends at m_pSpawnPoint; CD2 adds m_nPickupState/m_bEnablePositionReplication before the
        // two pointers and one more pointer (m_pGameMode), and its 16-byte alignment rounds 0x3A8 to 0x3B0.
        CD2_LAYOUT_CHECKS(cDynamicPickup,
            CD2_SIZE(cDynamicPickup, 0x3B0)
            CD2_OFFSET(cDynamicPickup, m_vVelocity, 0x380)
            CD2_OFFSET(cDynamicPickup, m_bMotionActive, 0x390)
            CD2_OFFSET(cDynamicPickup, m_fCantPickupTimer, 0x394)
            CD2_OFFSET(cDynamicPickup, m_nPickupState, 0x398)
            CD2_OFFSET(cDynamicPickup, m_bEnablePositionReplication, 0x399)
            CD2_OFFSET(cDynamicPickup, m_pNode, 0x39C)
            CD2_OFFSET(cDynamicPickup, m_pSpawnPoint, 0x3A0)
            CD2_OFFSET(cDynamicPickup, m_pGameMode, 0x3A4))
    };
}
