// STAND-IN: RuffKing's cReplicationManager (Network/cReplicationManager.h), the lists of the replicated objects by
// network data type. CD2 0x82829E20 and 0x82814AB0 reach an object's list at +0x10 + 0x10 * type of the manager at
// 0x83801560; the first 0x10 bytes and the word after each list are not modelled.
#ifndef CD2_NETWORK_CREPLICATIONMANAGER_H
#define CD2_NETWORK_CREPLICATIONMANAGER_H

#include "cd2/layout.h"
#include "fun_runtime/pointer_list.h"
#include "network/SNetworkHeader.h"

class cReplicatedClass;

namespace Network
{
    // RuffKing's name; CD2's keeps the list and one more word.
    struct tReplicatedObjectType
    {
        Fun_Runtime::cPointerList<cReplicatedClass *> m_vReplicatedObjects;     // 0x0
        unsigned char m_unknownC[0x10 - 0xC];

        CD2_LAYOUT_CHECKS(tReplicatedObjectType, CD2_SIZE(tReplicatedObjectType, 0x10))
    };

    class cReplicationManager
    {
    public:
        // RuffKing's name, out of line there; CD2 expands it into cReplicatedClass::InitReplicatedClass (0x82829E20).
        void RegisterReplicatedClass(cReplicatedClass *pRepClass);
        // RuffKing's cReplicationManager::UnRegisterReplicatedClass(cReplicatedClass *), called through
        // g_pReplicationManager there. CD2 0x82814AB0 takes the replicated class as its only argument (it first calls
        // the class's GetReplicatedObjectType) and reads the manager's state from globals: the static member is our
        // reading.
        static void UnRegisterReplicatedClass(cReplicatedClass *pRepClass);
        // RuffKing's names, except for the last parameter, which its functions lack: SendTermPacket (CD2 0x82814D20) sends
        // it for a vehicle, and only cVehicle::TermForReuse (0x82303020) passes one, bit 26 of a flag word. CD2 0x82814FB0
        // is the broadcast.
        static void SendTermPacket(unsigned char nNode, cReplicatedClass *pRepClass, bool bForceDelete, bool bVehicleFlag);
        static void BroadcastTermPacket(cReplicatedClass *pRepClass, bool bForceDelete, bool bDoLODCheck, bool bVehicleFlag);
        // RuffKing's; CD2 0x82815098, for an object that is known by its ID and type only. RuffKing's sender for one node
        // is expanded into it.
        static void SendTermPacket(unsigned char nNode, unsigned int nReplicatedObjectID, unsigned int nReplicatedObjectType,
            bool bForceDelete);
        static void BroadcastTermPacket(unsigned int nReplicatedObjID, unsigned int nObjectType, bool bForceDelete);
        // RuffKing's names; CD2 0x82814BE8, 0x828151B8 and 0x82815260.
        bool SendReplicationData(unsigned char nNodeID, cReplicatedClass *pRepClass, SNetworkHeader::etPacketType ePacketType);
        void SendInitPacket(cReplicatedClass *pRepClass, unsigned char nNodeID);
        void SendInitRequestPacket(unsigned int nObjectID, unsigned int nObjectIDBits, SNetworkHeader::etNetworkDataType eType,
            unsigned char nNodeID, bool bOwnershipTimeStamp, unsigned int nOwnershipTimeStamp);
        // RuffKing's (out of line there, 0x829A8B28); CD2 expands it into cLODList::ProcessNextItem (0x828127B0).
        inline void WriteSingleObject(cReplicatedClass *pRepClass, int nNodeID);
        // Name ours; CD2 expands it into WriteSingleObject, SendInitPacket and TickWriteNoLOD: there is nothing to send
        // when the object wrote no field.
        inline bool SendWrittenData(unsigned char nNodeID, cReplicatedClass *pRepClass,
            SNetworkHeader::etPacketType ePacketType);
        // Name ours, not in RuffKing; CD2 0x82814F20: outside of a running session vehicles, props, squads, equipment and
        // harpoons are not replicated.
        static bool IsReplicationBlocked(SNetworkHeader::etNetworkDataType eType);

        unsigned char m_unknown0[0x10];
        tReplicatedObjectType m_aReplicatedTypes[SNetworkHeader::eNDT_Invalid]; // 0x10

        CD2_LAYOUT_CHECKS(cReplicationManager, CD2_OFFSET(cReplicationManager, m_aReplicatedTypes, 0x10))
    };

    extern cReplicationManager *g_pReplicationManager; // CD2 0x83801560
}

#endif // CD2_NETWORK_CREPLICATIONMANAGER_H
