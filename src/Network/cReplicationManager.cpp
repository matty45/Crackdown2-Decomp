// src/Network/cReplicationManager.cpp
//
// RuffKing's cReplicationManager.obj (Libraries/Shared/Network): the replicated objects by type, and the packets about
// them. The address range and its evidence are in config/splits.txt. The open functions:
//     py -I tools/cd2.py tasks src/Network/cReplicationManager.cpp

#include "network/cReplicationManager.h"
#include "network/cReplicatedClass.h"
#include "network/NETWORK_SEND_QUEUE_OPTIONS.h"
#include "network/NetP2P.h"
#include "network/netcrackdown.h"
#include "network/SNetGlobalData.h"
#include "network/SNetworkHeader.h"
#include "GameManagement/cGameModeManager.h"
#include "GameManagement/cGameModeSession.h"
#include "Replay/cReplaySystemCD2.h"

namespace Network
{
    bool cReplicationManager::SendReplicationData(unsigned char nNodeID, cReplicatedClass *pRepClass,
        SNetworkHeader::etPacketType ePacketType)
    {
        if (!cReplaySystemCD2::g_ReplaySystemCD2.IsPlaying())
        {
            NETWORK_SEND_QUEUE_OPTIONS options(NETWORK_SEND_QUEUE_OPTIONS::AVERAGE_PRIORITY, 0, 0);
            SBitStream &rStream = cReplicatedClass::m_BitStream;
            if (pRepClass->m_ForceReliableThisFrame)
            {
                if (ePacketType == SNetworkHeader::ePT_Init)
                {
                    Network::SendReplicationData(nNodeID, reinterpret_cast<unsigned char *>(rStream.m_pData),
                        rStream.SizeInBytes(), &NETWORK_SEND_QUEUE_OPTIONS::DefaultPriority(), 3);
                }
                else
                {
                    unsigned int nFlags = 1;
                    if (pRepClass->IsSequential())
                        nFlags = 3;
                    Network::SendReplicationData(nNodeID, reinterpret_cast<unsigned char *>(rStream.m_pData),
                        rStream.SizeInBytes(), &options, nFlags);
                }
                pRepClass->m_ForceReliableThisFrame = 0;
            }
            else
            {
                Network::SendReplicationData(nNodeID, reinterpret_cast<unsigned char *>(rStream.m_pData),
                    rStream.SizeInBytes(), &options, 0);
            }
            pRepClass->m_LastForcedSendTimeStamp[nNodeID] = GetSharedTime();
            return true;
        }
        return false;
    }

    void cReplicationManager::SendTermPacket(unsigned char nNode, cReplicatedClass *pRepClass, bool bForceDelete,
        bool bVehicleFlag)
    {
        if (CanSendGameMessages())
        {
            unsigned int aBuffer[64];
            SBitStream stream;
            stream.InitForWrite(aBuffer, sizeof(aBuffer));
            etGameMessageType messageType = pRepClass->GetTermMessageType();
            SNetworkHeader header(&stream);
            header.WriteHeader(SNetworkHeader::eNDT_Invalid, messageType, SNetworkHeader::ePT_Init);
            stream.WriteUInt32(5, pRepClass->GetReplicatedObjectType());
            if (pRepClass->GetNumObjectIDBits())
                stream.WriteUInt32(pRepClass->GetNumObjectIDBits(), pRepClass->m_nObjectID);
            stream.WriteUInt32(1, bForceDelete ? 1 : 0);
            if (pRepClass->GetReplicatedObjectType() == SNetworkHeader::eNDT_Vehicle)
                stream.WriteUInt32(1, bVehicleFlag ? 1 : 0);
            stream.RoundUp();
            unsigned int nFlags = 3;
            if (messageType <= 34)
                nFlags = 0x803;
            SendMessageData(nNode, reinterpret_cast<unsigned char *>(stream.m_pData), stream.SizeInBytes(), messageType,
                &NETWORK_SEND_QUEUE_OPTIONS::DefaultPriority(), nFlags);
            pRepClass->m_bInitPacketSent[nNode] = false;
        }
    }

    bool cReplicationManager::IsReplicationBlocked(SNetworkHeader::etNetworkDataType eType)
    {
        GameManagement::cGameModeSession *pSession = GameManagement::RetGameModeManager()->RetCurrentGameModeSession();
        if (!pSession || pSession->m_eGameModeStatus == GameManagement::eGMMS_PostGame
            || pSession->m_nPendingDeletionFlags > 0)
        {
            if (eType == SNetworkHeader::eNDT_Prop || eType == SNetworkHeader::eNDT_Equipment
                || eType == SNetworkHeader::eNDT_Vehicle || eType == SNetworkHeader::eNDT_Squad
                || eType == SNetworkHeader::eNDT_Harpoon)
                return true;
        }
        return false;
    }

    void cReplicationManager::BroadcastTermPacket(cReplicatedClass *pRepClass, bool bForceDelete, bool bDoLODCheck,
        bool bVehicleFlag)
    {
        if (IsReplicationBlocked(pRepClass->GetReplicatedObjectType()))
            return;
        for (int i = 0; i < 16; ++i)
        {
            if (i != RetLocalNodeID() && g_NetP2P.IsValidNode(i))
            {
                if (!bDoLODCheck || bForceDelete || pRepClass->m_LOD[i] != -1)
                    SendTermPacket(i, pRepClass, bForceDelete, bVehicleFlag);
            }
        }
    }

    void cReplicationManager::SendTermPacket(unsigned char nNode, unsigned int nReplicatedObjectID,
        unsigned int nReplicatedObjectType, bool bForceDelete)
    {
        if (CanSendGameMessages())
        {
            unsigned int aBuffer[64];
            SBitStream stream;
            stream.InitForWrite(aBuffer, sizeof(aBuffer));
            SNetworkHeader header(&stream);
            header.WriteHeader(SNetworkHeader::eNDT_Invalid, eGMT_TermObject, SNetworkHeader::ePT_Init);
            stream.WriteUInt32(5, nReplicatedObjectType);
            stream.WriteUInt32(32, nReplicatedObjectID);
            stream.WriteUInt32(1, bForceDelete ? 1 : 0);
            stream.RoundUp();
            SendMessageData(nNode, reinterpret_cast<unsigned char *>(stream.m_pData), stream.SizeInBytes(),
                eGMT_TermObject, &NETWORK_SEND_QUEUE_OPTIONS::DefaultPriority(), 0x803);
        }
    }

    void cReplicationManager::BroadcastTermPacket(unsigned int nReplicatedObjID, unsigned int nObjectType,
        bool bForceDelete)
    {
        if (IsReplicationBlocked(static_cast<SNetworkHeader::etNetworkDataType>(nObjectType)))
            return;
        for (int i = 0; i < 16; ++i)
        {
            if (i != RetLocalNodeID() && g_NetP2P.IsValidNode(i))
                SendTermPacket(i, nReplicatedObjID, nObjectType, bForceDelete);
        }
    }

    void cReplicationManager::SendInitPacket(cReplicatedClass *pRepClass, unsigned char nNodeID)
    {
        if (IsReplicationBlocked(pRepClass->GetReplicatedObjectType()))
            return;
        pRepClass->SetRecentBufferNode(nNodeID);
        pRepClass->ReplicateWrite(SNetworkHeader::ePT_Init, true);
        if (SendWrittenData(nNodeID, pRepClass, SNetworkHeader::ePT_Init))
            pRepClass->m_bInitPacketSent[nNodeID] = true;
    }

    void cReplicationManager::SendInitRequestPacket(unsigned int nObjectID, unsigned int nObjectIDBits,
        SNetworkHeader::etNetworkDataType eType, unsigned char nNodeID, bool bOwnershipTimeStamp,
        unsigned int nOwnershipTimeStamp)
    {
        if (IsReplicationBlocked(eType))
            return;
        unsigned int aBuffer[64];
        SBitStream stream;
        stream.InitForWrite(aBuffer, sizeof(aBuffer));
        SNetworkHeader header(&stream);
        header.WriteHeader(SNetworkHeader::eNDT_Invalid, eGMT_InitRequest, SNetworkHeader::ePT_Init);
        stream.WriteUInt32(5, eType);
        stream.WriteBool(bOwnershipTimeStamp);
        if (bOwnershipTimeStamp)
            stream.WriteUInt32(32, nOwnershipTimeStamp);
        stream.WriteUInt32(nObjectIDBits, nObjectID);
        stream.RoundUp();
        SendMessageData(nNodeID, reinterpret_cast<unsigned char *>(stream.m_pData), stream.SizeInBytes(),
            eGMT_InitRequest, &NETWORK_SEND_QUEUE_OPTIONS::DefaultPriority(), 0x800);
    }
}
