// STAND-IN: RuffKing 24-slot order/size; CD2 table 0x8213FDF0, destructor slot 7.
#ifndef CD2_NETWORK_CREPLICATEDCLASS_H
#define CD2_NETWORK_CREPLICATEDCLASS_H
#include <xtl.h>
#include <ppcintrinsics.h>
#include "fun_runtime/class.h"
#include "Network/SNetworkHeader.h"
#include "network/SBitStream.h"
#include "network/cReplicationManager.h"
#include "cd2/memory.h"
namespace Fun_Runtime { class Vec3; }
class cReplicatedClass;
// Descriptive name ours: CD2 0x82743618 passes this active object to _AllocateUInt32;
// _AllocateUInt32Bits (0x8282B490) reads the same pointer internally.
extern cReplicatedClass *g_pActiveReplicationClass;
// RuffKing's per-field replication state (NetReplicationCD2.h, 0x14 bytes, as CD2's: cProp::SetPingedFieldStatesForNode
// (0x827303C0) reaches RuffKing's field 3 at +0x3C, and cVehicle's (0x826CE5A0) field 12 at +0xF0).
struct sReplicatedField
{
    enum etReplicatedFieldState
    {
        Normal = (1 << 0),
        WriteAlwaysOnce = (1 << 1),
        WriteAlways = (1 << 2),
        WriteSkipOnce = (1 << 3),
        WriteSkip = (1 << 4),
        WriteReliable = (1 << 5),
        WriteFastOnChange = (1 << 6),
    };
    unsigned char m_iFieldState[16];                    // 0x0
    unsigned short m_iRecentOffset;                     // 0x10
    unsigned char m_iInitialFieldState;                 // 0x12
    // RuffKing's inline (its out-of-line copy 0x829D1210); CD2 inlines it as one byte store.
    void SetState(etReplicatedFieldState state, unsigned char nNodeID) { m_iFieldState[nNodeID] = (unsigned char)state; }
    // RuffKing's inline (0x829D12D0); CD2 expands it into ResetReplicatedClassForReuse.
    void OrInState(etReplicatedFieldState state, unsigned char nNodeID) { m_iFieldState[nNodeID] |= (unsigned char)state; }
    CD2_LAYOUT_CHECKS(sReplicatedField, CD2_SIZE(sReplicatedField, 0x14))
};
// CD2 cMissionBase places this base at +0x10 after a four-byte registered-class base.
// The reference starts its first field at +0x10 and its bit stream at +0x20.
__declspec(align(16)) class cReplicatedClass
{
public:
    virtual const Fun_Runtime::cClass &RetClass() const;
    virtual bool IsA(const Fun_Runtime::cClass &) const;
    virtual void CalculateRelevancy(int);
    virtual void CalculateLOD(int);
    virtual bool CanSendTermPacketOnNotRelevant() const;
    virtual bool IsInLODRange(unsigned char);
    virtual bool IsSequential() const = 0;
    virtual ~cReplicatedClass();
    virtual void ReplicateInitialFields();
    virtual void ReplicateFields();
    virtual void ReplicateHeaderData();
    virtual void SkipDefaultReplicatedFields();
    virtual void ReplicateFieldsRead();
    virtual void ReplicateFieldsWrite();
    virtual bool IsOwnedLocally() = 0;
    virtual void SendNetInitRequestMsg();
    virtual unsigned int GetNumObjectIDBits() const;
    virtual unsigned int GetOwnerShipTimeStamp();
    virtual etGameMessageType GetTermMessageType() const;
    virtual void SetReplicatedObjectID(unsigned int);
    virtual void SetPingedFieldStatesForNode(unsigned char) = 0;
    virtual void SetOwnerShipTimeStamp(unsigned int);
    virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const = 0;
    virtual unsigned int GetMaxReplicatedFields() const = 0;
    cReplicatedClass(); // CD2 0x82829C08
private:
    unsigned char m_unknown4[0x10 - 4];
    // Reference name; CD2 current-node state writes read this word at +0x10.
    int m_CurrentRecentBufferNode;
protected:
    // RuffKing's names, types and offsets; the _Allocate* writers (CD2 0x8282AF40..0x8282BBE8) store each value at
    // m_pRecentPtr + m_iTotalSize and at its field's recent offset.
    unsigned char *m_pRecentPtr;                        // 0x14
    unsigned int m_DataReceivedTimestamp;               // 0x18
private:
    unsigned char m_unknown1C[0x20 - 0x1C];
protected:
    // RuffKing's name and offset; ReplicateGlobalPosition (0x8282C328) reads from it and rewinds its bit offset (+0x24).
    SBitStream m_ReadBitStream;                         // 0x20
    // RuffKing's names and offsets; SetFieldStateForNode reads both.
    sReplicatedField *m_pReplicatedFields;              // 0x30
    // RuffKing's name and offset.
    unsigned int m_nOwnerShipTimeStamp;                 // 0x34
public:
    // RuffKing NetReplicationCD2.h names the object ID; CD2 SetReplicatedObjectID at 0x82C2BEA0 stores +0x38.
    unsigned int m_nObjectID;
    // RuffKing's name and offset; cTacticalObjective::TermReplication (0x82475E50) stores 0xFF here.
    unsigned int m_nNodeID;                             // 0x3C
    // Reference static (NetReplicationCD2.h); CD2 0x832A6D90, the scratch stream ReplicateHeaderData writes. CD2
    // initialises it in its data: { m_BitStreamBuffer, 0, 0xFFFFFFFF, 65536 * 32 }. No file defines it yet: with the
    // definition in NetReplicationCD2.cpp, the LTCG model of a file that writes the stream leaves that object out.
    static SBitStream m_BitStream;
    // Reference statics: the stream's words, and the fields and values of an object being replicated for the first time
    // (CD2 0x83780120 and 0x8377DD20).
    static unsigned int m_BitStreamBuffer[65536];
    static unsigned char m_InitialReplicationScratchBuffer[9216];
    // CD2 0x8282BE80 reads/writes a 16-bit field by ID (name ours); cTacticalObjective::ReplicateFields passes
    // the address of an `unsigned short` local. Same shape as ReplicateUInt32 below.
    bool ReplicateUInt16(unsigned short *pVal, int field);
    // Reference name; CD2 0x8282BF10, the bit-count form, as for the 8- and 32-bit overloads.
    bool ReplicateUInt16(unsigned short *pVal, int field, unsigned int bits);
    // Reference names (NetReplicationCD2.h, minus the debug field-name parameter): CD2 0x8282C160, 0x8282C1F8 and
    // 0x8282C290 have ReplicateGlobalPosition's shape, reading through SBitStream's Read16BitVector3 (0x828188C0),
    // ReadOrientation (0x8220D7A0) and ReadFlatOrientation (0x82818960) and writing through the three writers below.
    bool Replicate16BitVector3(__vector4 *pVal, int field);
    bool ReplicateOrientation(__vector4 *pVal, int field);
    bool ReplicateFlatOrientation(__vector4 *pVal, int field);
    // Reference names; CD2 0x8282CD08, 0x8282CE20 and 0x8282CF28 (the vector in v1, the field in r4).
    void Write16BitVector3(__vector4 val, int field, char *pszField);
    void WriteOrientation(__vector4 val, int field, char *pszField);
    void WriteFlatOrientation(__vector4 val, int field, char *pszField);
    // Reference names (NetReplicationCD2.h, minus the debug field-name parameter): the scalar replicators' writers, CD2
    // 0x8282C458, 0x8282C558 (8-bit), 0x8282C658 (int), 0x8282C748, 0x8282C840 (16-bit), 0x8282C940, 0x8282CA30
    // (32-bit), 0x8282CB28 (float, in f1 with the field in r5) and 0x8282D170 (bool).
    void WriteUInt8(unsigned char val, int field, char *pszField);
    void WriteUInt8(unsigned char val, int field, unsigned int bits, char *pszField);
    void WriteInt(int val, int field, char *pszField);
    void WriteUInt16(unsigned short val, int field, char *pszField);
    void WriteUInt16(unsigned short val, int field, unsigned int bits, char *pszField);
    void WriteUInt32(unsigned int val, int field, char *pszField);
    void WriteUInt32(unsigned int val, int field, unsigned int bits, char *pszField);
    void WriteFloat(float val, int field, char *pszField);
    void WriteBool(bool val, int field, char *pszField);
    // Reference name (NetReplicationCD2.h) for 0x8282C0D0; cAgencySquadChopper::ReplicateFields (0x826F5C58) tests
    // its result before storing the value.
    bool ReplicateFloat(float *pVal, int field);
    // Reference name; CD2 0x8282C3C0 (cAgencySquadChopper::ReplicateFields passes a bool local and field 0x22).
    bool ReplicateBool(bool *pVal, int field);
    // Reference name (NetReplicationCD2.h), without the reference build's debug-name parameter. CD2 0x8282C328 reads
    // through SBitStream::ReadGlobalPosition (0x82818A58) and writes through WriteGlobalPosition, so it is RuffKing's
    // ReplicateGlobalPosition, not its ReplicateXMVECTOR3.
    bool ReplicateGlobalPosition(__vector4 *pVal, int field);
    // Reference names; CD2 0x8282DAB8 and 0x8282D068 (the latter without the debug-name parameter: the vector in v1,
    // the field in r4).
    unsigned int ReadField(unsigned int nExpectedField);
    void WriteGlobalPosition(__vector4 val, int field, char *pszField);
    // RuffKing's (out of line there, 0x829D0E00); CD2 expands it into ReplicateBool (0x8282C3C0).
    bool ReadBool()
    {
        if (m_ReadBitStream.ReadUInt32(1))
            return true;
        return false;
    }
    // RuffKing's (out of line there, 0x829D0A40); CD2 expands it in ReplicateGlobalPosition's mismatch path.
    void RestoreField()
    {
        if (m_bFieldMode == 1)
            m_ReadBitStream.m_BitOffset -= m_iFieldsBits;
    }
    // Reference name (NetReplicationCD2.h, minus its debug field-name parameter as for ReplicateUInt32). CD2 0x8282BDF0
    // is the signed form; cDeathMatchParticipant::ReplicateFields passes its `int` points field.
    bool ReplicateInt(int *pVal, int field);
    // CD2 0x8282BFA8 reads/writes a 32-bit field and returns whether it was processed.
    // Reference name; CD2 omits the reference build's debug field-name parameter.
    bool ReplicateUInt32(unsigned int *value, int field);
    // Bit-field form; CD2 0x8282C038 (cMag::ReplicateFields 0x8260D580 reads two 22-bit link IDs), matching
    // the 8-bit overload's bit-count argument.
    bool ReplicateUInt32(unsigned int *value, int field, unsigned int bits);
    // Reference names; CD2 0x8282BCC8 (two-argument form, cAmbientEventMission::ReplicateFields, 0x8248E248)
    // and 0x8282BD58 (bit-field form, called by cAgencyATV::ReplicateFields 0x826E91B8 with 3 bits).
    bool ReplicateUInt8(unsigned char *pVal, int field);
    bool ReplicateUInt8(unsigned char *pVal, int field, unsigned int bits);
    // CD2 0x8282AF40 / 0x8282B038. Every caller of these two, _AllocateUInt32Bits, _AllocateFloat and the vector writers
    // calls them on g_pActiveReplicationClass, so LTCG dropped their `this`: they load the pointer themselves.
    void _AllocateUInt8(unsigned char value, int field, sReplicatedField::etReplicatedFieldState state);
    void _AllocateUInt8Bits(unsigned char value, int field, unsigned int bits,
        sReplicatedField::etReplicatedFieldState state);
    // CD2 0x8282BBE8 retains the explicit replication-object argument.
    void _AllocateBool(bool value, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference names; CD2 0x8282B7D8 and 0x8282BAA8.
    void _AllocateOrientation(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state);
    void _AllocateGlobalPosition(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference name; CD2 0x8282B588.
    void _AllocateFloat(float val, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference name (NetReplicationCD2.h); CD2 0x8282B698.
    void _Allocate16BitVector3(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state);
    void _AllocateUInt32(unsigned int value, int field, sReplicatedField::etReplicatedFieldState state);
    // CD2 0x8282B130, the 16-bit form: cTacticalObjective::ReplicateInitialFields passes a zero-extended ushort.
    void _AllocateUInt16(unsigned short value, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference name; CD2 0x8282B490.
    void _AllocateUInt32Bits(unsigned int value, int field, unsigned int bits,
        sReplicatedField::etReplicatedFieldState state);
    // RuffKing's name; CD2 0x82829E20, called by cTacticalObjective's InitReplication.
    void InitReplicatedClass(void *pData, bool bAddToHash);
    // RuffKing's name; CD2 0x82829EB0: sends the object's packet, the first one (ePT_Init) with every field.
    void ReplicateWrite(SNetworkHeader::etPacketType ePacketType, bool bLODReplication);
    // RuffKing's names (out of line there, 0x829D2958, 0x829D1AB8 and 0x829D0918); CD2 expands them into ReplicateWrite.
    void BeginInitialReplicationRead(int maxFieldCount);
    void BeginInitialReplication(int maxFieldCount);
    void EndInitialReplication();
    // RuffKing's name; CD2 0x82829D08: every replicated field is sent again and the network state starts afresh.
    void ResetReplicatedClassForReuse();
    // RuffKing's (out of line there, 0x829D08C8: the flag test, then the manager's UnRegisterReplicatedClass). CD2
    // expands it: cTimeOfDay's destructor (0x82774280) tests +0x224 through its cReplicatedClass base and passes that
    // base to 0x82814AB0.
    void TermReplicatedClass()
    {
        if (m_bRegisteredWithReplicationManager)
            Network::cReplicationManager::UnRegisterReplicatedClass(this);
    }
protected:
    // RuffKing's names, types and offsets; the _Allocate* writers advance the two sizes and raise the field count.
    unsigned char *m_pRecentlySent[16];                 // 0x40
    unsigned short m_iTotalSize;                        // 0x80
    unsigned short m_iTotalRecentSize;                  // 0x82
    unsigned short m_iTotalFieldsCount;                 // 0x84
    // RuffKing's name and offset: the bit count of the field just read, which RestoreField rewinds.
    unsigned char m_iFieldsBits;                        // 0x86
    unsigned char m_iHasBeenReplicated;                 // 0x87
    // RuffKing's (out of line there, 0x829D22E8, where the else branch only asserts); CD2 inlines it into cVehicle's
    // SetPingedFieldStatesForNode.
    void SetFieldStateForNode(unsigned char nNodeID, sReplicatedField::etReplicatedFieldState state, int field)
    {
        if (m_iHasBeenReplicated & 6)
            m_pReplicatedFields[field].SetState(state, nNodeID);
    }
public:
    // Reference API, inlined by CD2 cFinalMission::ReplicateInitialFields.
    void SetFieldStateForCurrentNode(int state, int field)
    {
        SetFieldStateForNode(static_cast<unsigned char>(m_CurrentRecentBufferNode),
            static_cast<sReplicatedField::etReplicatedFieldState>(state), field);
    }
    // Descriptive name ours: CD2 0x8282DB78 sets one field's state (WriteAlways) for every node.
    void SetFieldStateForAllNodes(int field);
    // RuffKing's (out of line there, 0x829D2438, 0x829D1388, 0x829D1510 and 0x829D0ED0); CD2 expands them into the
    // _Allocate* writers: the first-time allocation raises the field count and advances both sizes, by whole words, and a
    // field whose state for the current node has a skip flag drops WriteSkipOnce and is not written.
    void UpdateFieldCount(int fieldIn)
    {
        if (fieldIn + 1 > m_iTotalFieldsCount)
            m_iTotalFieldsCount = (unsigned short)(fieldIn + 1);
    }
    void UpdateTotalSize(int newSize)
    {
        m_iTotalSize = (unsigned short)(m_iTotalSize + ((newSize + 3) & ~3));
    }
    void UpdateTotalRecentSize(int newSize)
    {
        m_iTotalRecentSize = (unsigned short)(m_iTotalRecentSize + ((newSize + 3) & ~3));
    }
    bool CheckFieldSkipFlags(int field)
    {
        unsigned char nNodeID = (unsigned char)m_CurrentRecentBufferNode;
        sReplicatedField &rField = m_pReplicatedFields[field];
        if (rField.m_iFieldState[nNodeID] & (sReplicatedField::WriteSkipOnce | sReplicatedField::WriteSkip))
        {
            rField.m_iFieldState[nNodeID] &= ~sReplicatedField::WriteSkipOnce;
            return true;
        }
        return false;
    }
    // RuffKing's (0x829D0E48); CD2 expands it into the Write* methods: a field whose state for the current node has an
    // always flag is sent even when unchanged, and drops WriteAlwaysOnce.
    bool CheckFieldAlwaysFlags(int field)
    {
        unsigned char nNodeID = (unsigned char)m_CurrentRecentBufferNode;
        sReplicatedField &rField = m_pReplicatedFields[field];
        if (rField.m_iFieldState[nNodeID] & (sReplicatedField::WriteAlwaysOnce | sReplicatedField::WriteAlways))
        {
            rField.m_iFieldState[nNodeID] &= ~sReplicatedField::WriteAlwaysOnce;
            return true;
        }
        return false;
    }
    // Reference name, an inline there (Burn NetReplicationCD2.h): a reliable field makes the whole packet reliable.
    void DoReliableFlagCheck(int field)
    {
        sReplicatedField &rField = m_pReplicatedFields[field];
        m_ForceReliableThisFrame |= rField.m_iInitialFieldState & sReplicatedField::WriteReliable;
        m_ForceReliableThisFrame |= rField.m_iFieldState[m_CurrentRecentBufferNode] & sReplicatedField::WriteReliable;
    }
    unsigned short GetTotalFieldsCount() const { return m_iTotalFieldsCount; }
    // Reference names, inlines there.
    unsigned char *GetRecent() { return m_pRecentPtr; }
    void SetRecentBufferNode(int nNode)
    {
        m_CurrentRecentBufferNode = nNode;
        m_pRecentPtr = m_pRecentlySent[nNode];
    }
    void FreeReplicationFields()
    {
        if (m_pReplicatedFields)
        {
            delete[] m_pReplicatedFields;
            m_pReplicatedFields = 0;
        }
    }
    // Reference names (minus the debug field-name parameter); CD2 0x8282D268, 0x8282D320 (8-bit), 0x8282D3F0 (16-bit),
    // 0x8282D4A8, 0x8282D558 (32-bit, the first also WriteInt's), 0x8282D620 (float), 0x8282D6D0, 0x8282D7B8, 0x8282D820
    // (vectors) and 0x8282D888 (bool), which the Write* methods call when the field must be sent.
    void WriteAlwaysUInt8(unsigned char val, int field, char *pszField);
    void WriteAlwaysUInt8(unsigned char val, int field, unsigned int bits, char *pszField);
    void WriteAlwaysUInt16(unsigned short val, int field, char *pszField);
    void WriteAlwaysUInt32(unsigned int val, int field, char *pszField);
    void WriteAlwaysUInt32(unsigned int val, int field, unsigned int bits, char *pszField);
    void WriteAlwaysFloat(float val, int field, char *pszField);
    void WriteAlways16BitVector3(__vector4 val, int field, char *pszField);
    void WriteAlwaysOrientation(__vector4 val, int field, char *pszField);
    void WriteAlwaysFlatOrientation(__vector4 val, int field, char *pszField);
    void WriteAlwaysGlobalPosition(__vector4 val, int field, char *pszField);
    void WriteAlwaysBool(bool val, int field, char *pszField);
    void WriteAlwaysField(int field, char *pszField); // CD2 0x8282D950
    // Reference name; CD2 0x8282CC18.
    bool GetRecentValueXMVECTOR(int nNode, int field, __vector4 &vOut);
    // CD2 0x8282CC98, the 32-bit form (name ours, after RuffKing's GetRecentValueUInt16 and GetRecentValueBool).
    bool GetRecentValueUInt32(int nNode, int field, unsigned int &nOut);
    // RuffKing's names, types and offsets from here to m_bRegisteredWithReplicationManager (the same in CD2: the
    // equipment's CalculateLOD, 0x826066B0, stores its node's LOD at +0x154 + 4 * node).
    unsigned char m_iReadWrite;                         // 0x88
    unsigned char m_iSymetrical;
    unsigned char m_InitOrUpdate;
    unsigned char m_bFieldMode;
    unsigned char m_ReplicateMode;                      // 0x8C
    unsigned char m_nNextFieldID;
    unsigned int m_ForceReliableThisFrame;              // 0x90
    cReplicatedClass *m_pNextLODItem[16];               // 0x94
    cReplicatedClass *m_pPrevLODItem[16];               // 0xD4
    int m_Relevancy[16];                                // 0x114
    int m_LOD[16];                                      // 0x154
    bool m_bInitPacketSent[16];                         // 0x194
    unsigned int m_LastSendTimeStamp[16];               // 0x1A4
    unsigned int m_LastForcedSendTimeStamp[16];         // 0x1E4
public:
    // RuffKing's name and offset; TermReplicatedClass tests it.
    bool m_bRegisteredWithReplicationManager;           // 0x224
private:
    unsigned char m_unknown225[0x230 - 0x225];
    CD2_LAYOUT_CHECKS(cReplicatedClass, CD2_SIZE(cReplicatedClass, 0x230)
        CD2_OFFSET(cReplicatedClass, m_CurrentRecentBufferNode, 0x10)
        CD2_OFFSET(cReplicatedClass, m_pRecentPtr, 0x14)
        CD2_OFFSET(cReplicatedClass, m_ReadBitStream, 0x20)
        CD2_OFFSET(cReplicatedClass, m_nOwnerShipTimeStamp, 0x34)
        CD2_OFFSET(cReplicatedClass, m_iTotalSize, 0x80)
        CD2_OFFSET(cReplicatedClass, m_iTotalFieldsCount, 0x84)
        CD2_OFFSET(cReplicatedClass, m_pReplicatedFields, 0x30)
        CD2_OFFSET(cReplicatedClass, m_iFieldsBits, 0x86)
        CD2_OFFSET(cReplicatedClass, m_iHasBeenReplicated, 0x87)
        CD2_OFFSET(cReplicatedClass, m_nObjectID, 0x38)
        CD2_OFFSET(cReplicatedClass, m_nNodeID, 0x3C)
        CD2_OFFSET(cReplicatedClass, m_LOD, 0x154)
        CD2_OFFSET(cReplicatedClass, m_LastForcedSendTimeStamp, 0x1E4)
        CD2_OFFSET(cReplicatedClass, m_bRegisteredWithReplicationManager, 0x224))
};
inline bool Network::cReplicationManager::SendWrittenData(unsigned char nNodeID, cReplicatedClass *pRepClass,
    SNetworkHeader::etPacketType ePacketType)
{
    if (cReplicatedClass::m_BitStream.m_BitOffset != 0)
        return SendReplicationData(nNodeID, pRepClass, ePacketType);
    return false;
}
inline void Network::cReplicationManager::WriteSingleObject(cReplicatedClass *pRepClass, int nNodeID)
{
    if (pRepClass->m_bInitPacketSent[nNodeID])
    {
        pRepClass->SetRecentBufferNode(nNodeID);
        pRepClass->ReplicateWrite(SNetworkHeader::ePT_Update, true);
        SendWrittenData(nNodeID, pRepClass, SNetworkHeader::ePT_Update);
    }
}
inline void Network::cReplicationManager::RegisterReplicatedClass(cReplicatedClass *pRepClass)
{
    m_aReplicatedTypes[pRepClass->GetReplicatedObjectType()].m_vReplicatedObjects.push_back(pRepClass);
    pRepClass->m_bRegisteredWithReplicationManager = true;
}
#endif
