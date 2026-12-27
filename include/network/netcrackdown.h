// Network debug switches. Burn defines both in Network/netcrackdown.cpp (RuffKing: g_EnableNewVehicleInterp in
// Core/SystemDebugCommands.cpp, g_CullVehicleInterpOnCollision in Vehicle/cvehicle.cpp); CD2 toggles them from the
// adjacent functions 0x825D9598 and 0x825D95F0. cVehicle's UpdateNetworkInterpolation (0x826DC888) passes the first
// (CD2 0x83800B34) to cNetDynamicBody's, and EndInterpolationOptional (0x826DAA40) tests the second (0x83800E06).
#ifndef NETWORK_NETCRACKDOWN_H
#define NETWORK_NETCRACKDOWN_H
#include "network/SNetworkHeader.h"
extern bool g_EnableNewVehicleInterp;
extern bool g_CullVehicleInterpOnCollision;

class cGameBase;
struct NETWORK_SEND_QUEUE_OPTIONS;
namespace Network
{
    // RuffKing's name and signature (its netcrackdown.cpp). CD2 0x8281B9A8 returns null for ID -1 and otherwise looks the
    // ID up by type: characters (0 and 2), vehicles (3), props (4) and equipment (14).
    cGameBase *FindReplicatedObjectType(unsigned int nObjectID, unsigned char nObjectType);

    // RuffKing's names and signatures. CD2 0x8281AC40 and 0x8281B1A0; the first returns whether the message was sent.
    bool SendMessageData(unsigned char nNodeID, unsigned char *pData, unsigned int dataSize,
        const etGameMessageType messageType, const NETWORK_SEND_QUEUE_OPTIONS *pNetworkSendQueueOptions,
        unsigned int flags);
    void SendReplicationData(unsigned char nNodeID, unsigned char *pData, unsigned int dataSize,
        const NETWORK_SEND_QUEUE_OPTIONS *pNetworkSendQueueOptions, unsigned int flags);
}
#endif
