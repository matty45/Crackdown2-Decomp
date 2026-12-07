// STAND-IN: RuffKing 24-slot order/size; CD2 table 0x8213FDF0, destructor slot 7.
#ifndef CD2_NETWORK_CREPLICATEDCLASS_H
#define CD2_NETWORK_CREPLICATEDCLASS_H
#include <ppcintrinsics.h>
#include "fun_runtime/class.h"
#include "Network/SNetworkHeader.h"
#include "network/SBitStream.h"
namespace Fun_Runtime { class Vec3; }
enum etGameMessageType { };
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
    CD2_LAYOUT_CHECKS(sReplicatedField, CD2_SIZE(sReplicatedField, 0x14))
};
namespace Network
{
    // RuffKing's cReplicationManager::UnRegisterReplicatedClass(cReplicatedClass *), called through
    // g_pReplicationManager there. CD2 0x82814AB0 takes the replicated class as its only argument (it first calls the
    // class's GetReplicatedObjectType) and reads the manager's state from globals: the static member is our reading.
    class cReplicationManager
    {
    public:
        static void UnRegisterReplicatedClass(cReplicatedClass *pRepClass);
    };
}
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
private:
    unsigned char m_unknown4[0x10 - 4];
    // Reference name; CD2 current-node state writes read this word at +0x10.
    int m_CurrentRecentBufferNode;
    unsigned char m_unknown14[0x20 - 0x14];
protected:
    // RuffKing's name and offset; ReplicateGlobalPosition (0x8282C328) reads from it and rewinds its bit offset (+0x24).
    SBitStream m_ReadBitStream;                         // 0x20
    // RuffKing's names and offsets; SetFieldStateForNode reads both.
    sReplicatedField *m_pReplicatedFields;              // 0x30
private:
    unsigned char m_unknown34[0x38 - 0x34];
public:
    // RuffKing NetReplicationCD2.h names the object ID; CD2 SetReplicatedObjectID at 0x82C2BEA0 stores +0x38.
    unsigned int m_nObjectID;
    // RuffKing's name and offset; cTacticalObjective::TermReplication (0x82475E50) stores 0xFF here.
    unsigned int m_nNodeID;                             // 0x3C
    // Reference static (NetReplicationCD2.h); CD2 0x832A6D90, the scratch stream ReplicateHeaderData writes.
    static SBitStream m_BitStream;
    // CD2 0x8282BE80 reads/writes a 16-bit field by ID (name ours); cTacticalObjective::ReplicateFields passes
    // the address of an `unsigned short` local. Same shape as ReplicateUInt32 below.
    bool ReplicateUInt16(unsigned short *pVal, int field);
    // CD2 0x8282C160 reads one replicated field by ID (name ours); cFlocket::ReplicateFields calls it and compares
    // the byte at 0x88 with 199.
    void ReadVec3(Fun_Runtime::Vec3 *out, int id);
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
    void WriteGlobalPosition(__vector4 val, int field);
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
    // CD2 0x8282AF40 / 0x8282B038 use the active replication object internally.
    static void _AllocateUInt8(unsigned char value, int field, sReplicatedField::etReplicatedFieldState state);
    static void _AllocateUInt8Bits(unsigned char value, int field, unsigned int bits,
        sReplicatedField::etReplicatedFieldState state);
    // CD2 0x8282BBE8 retains the explicit replication-object argument.
    void _AllocateBool(bool value, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference name; CD2 0x8282BAA8 uses the active replication object like the other static allocate helpers.
    static void _AllocateXMVECTOR3(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference name; CD2 0x8282B588 reads the active replication object itself: its callers (cFlocket 0x826268A0,
    // cAgencySquadChopper 0x826F5AE8) pass the value in f1 and the field and state in r4/r5, as for a static.
    static void _AllocateFloat(float val, int field, sReplicatedField::etReplicatedFieldState state);
    // Reference name (NetReplicationCD2.h); CD2 0x8282B698, the same static form: cFlocket::ReplicateInitialFields
    // (0x826268A0) passes the vector in v1 and the field and state in r3/r4.
    static void _Allocate16BitVector3(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state);
    void _AllocateUInt32(unsigned int value, int field, sReplicatedField::etReplicatedFieldState state);
    // CD2 0x8282B130, the 16-bit form: cTacticalObjective::ReplicateInitialFields passes a zero-extended ushort.
    void _AllocateUInt16(unsigned short value, int field, sReplicatedField::etReplicatedFieldState state);
    // CD2 0x8282B490 uses the active replication object at 0x838015D8, so has no explicit this.
    // Reference method name; the static CD2 interface takes value, field, bit count and flags.
    static void _AllocateUInt32Bits(unsigned int value, int field, unsigned int bits,
        sReplicatedField::etReplicatedFieldState state);
    // RuffKing's name; CD2 0x82829E20, called by cTacticalObjective's InitReplication.
    void InitReplicatedClass(void *pData, bool bAddToHash);
    // RuffKing's (out of line there, 0x829D08C8: the flag test, then the manager's UnRegisterReplicatedClass). CD2
    // expands it: cTimeOfDay's destructor (0x82774280) tests +0x224 through its cReplicatedClass base and passes that
    // base to 0x82814AB0.
    void TermReplicatedClass()
    {
        if (m_bRegisteredWithReplicationManager)
            Network::cReplicationManager::UnRegisterReplicatedClass(this);
    }
private:
    unsigned char m_unknown40[0x86 - 0x40];
protected:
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
        CD2_OFFSET(cReplicatedClass, m_ReadBitStream, 0x20)
        CD2_OFFSET(cReplicatedClass, m_pReplicatedFields, 0x30)
        CD2_OFFSET(cReplicatedClass, m_iFieldsBits, 0x86)
        CD2_OFFSET(cReplicatedClass, m_iHasBeenReplicated, 0x87)
        CD2_OFFSET(cReplicatedClass, m_nObjectID, 0x38)
        CD2_OFFSET(cReplicatedClass, m_nNodeID, 0x3C)
        CD2_OFFSET(cReplicatedClass, m_LOD, 0x154)
        CD2_OFFSET(cReplicatedClass, m_LastForcedSendTimeStamp, 0x1E4)
        CD2_OFFSET(cReplicatedClass, m_bRegisteredWithReplicationManager, 0x224))
};
#endif
