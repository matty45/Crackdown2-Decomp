// STAND-IN: RuffKing's SNetworkHeader (Network/NetReplicationCD2.h), the writer of a packet's header.
#ifndef CD2_NETWORK_SNETWORKHEADER_H
#define CD2_NETWORK_SNETWORKHEADER_H

struct SBitStream;

// RuffKing's names; the values are CD2's, from the messages themselves (cReplicationManager's senders, 0x82815098 and
// 0x82815260).
enum etGameMessageType
{
    eGMT_None = 0,
    eGMT_TermObject = 17,
    eGMT_InitRequest = 27,
};

struct SNetworkHeader
{
    // RuffKing's first values, which CD2 keeps: 0x8281B9A8 looks 0 and 2 up as characters, 3 as vehicles and 4 as
    // props. CD2 has more types after them than RuffKing (its lookup knows none as 18, RuffKing's as 16).
    enum etNetworkDataType
    {
        eNDT_PlayerCharacter = 0,
        eNDT_SteeredCrowd = 1,
        eNDT_NPC = 2,
        eNDT_Vehicle = 3,
        eNDT_Prop = 4,
        eNDT_DynamicPickup = 7,
        eNDT_Squad = 8,
        // cEquipment's (0x8288CA00) and cHarpoonBolt's (0x825ECFA8) GetReplicatedObjectType return these.
        eNDT_Equipment = 14,
        eNDT_Harpoon = 15,
        eNDT_Invalid = 18,
    };
    // RuffKing's names and values; cReplicatedClass::ReplicateWrite (0x82829EB0) tests both.
    enum etPacketType
    {
        ePT_Init = 0,
        ePT_Update,
    };

    SNetworkHeader(SBitStream *pStreamIn) : pStream(pStreamIn) {}
    // RuffKing's name and parameters; CD2 0x8282DC48. Returns the bit offset of the three bits that hold the packet's
    // round-up, 0 for a message.
    unsigned int WriteHeader(etNetworkDataType dataType, etGameMessageType messageType, etPacketType packetType,
        unsigned int objectID, unsigned int nNumObjIDBits);
    // RuffKing's overload without an object ID (0x829D2748), out of line there; CD2 expands it into the senders of
    // messages (cReplicationManager::SendTermPacket, 0x82814D20) and keeps no copy.
    unsigned int WriteHeader(etNetworkDataType dataType, etGameMessageType messageType, etPacketType packetType);

    SBitStream *pStream;                                // 0x0
};
#endif
