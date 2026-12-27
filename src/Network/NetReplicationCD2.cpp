// src/Network/NetReplicationCD2.cpp
//
// cReplicatedClass's replication code (RuffKing's NetReplicationCD2.obj, Libraries/Shared/Network/NetReplicationCD2.cpp).
// The address range and its evidence are in config/splits.txt; the class is declared in network/cReplicatedClass.h.
// CD2's build drops the reference build's debug field-name parameters. The open functions:
//     py -I tools/cd2.py tasks src/Network/NetReplicationCD2.cpp

#include "network/cReplicatedClass.h"
#include "network/cPositionalProxy.h"
#include "network/NetObjectID.h"
#include "network/NetP2P.h"
#include "network/SNetGlobalData.h"
#include "Replay/cReplaySystemCD2.h"
#include "fun_runtime/pointer_list_impl.h"
#include "fun_runtime/vec3.h"
#include <xnamath.h>

unsigned char cReplicatedClass::m_InitialReplicationScratchBuffer[9216];
// RuffKing's name: the level of detail every object has for every node, 0.
static int STATIC_NET_LOD_HACK;

void cPositionalProxy::ResetProxy()
{
    cBaseProxy::ResetProxy();
    m_CurrentData.m_Position = XMVectorZero();
    m_CurrentData.m_Velocity = XMVectorZero();
    m_CurrentData.m_Orientation = XMQuaternionIdentity();
    m_CurrentData.m_AngularVelocity = XMVectorZero();
    m_PreviousData.m_Position = XMVectorZero();
    m_PreviousData.m_Velocity = XMVectorZero();
    m_PreviousData.m_Orientation = XMQuaternionIdentity();
    m_PreviousData.m_AngularVelocity = XMVectorZero();
    m_RenderData.m_Position = XMVectorZero();
    m_RenderData.m_Velocity = XMVectorZero();
    m_RenderData.m_Orientation = XMQuaternionIdentity();
    m_RenderData.m_AngularVelocity = XMVectorZero();
}

cReplicatedClass::cReplicatedClass()
{
    m_pReplicatedFields = 0;
    for (int i = 0; i < 16; ++i)
    {
        m_pRecentlySent[i] = 0;
        m_Relevancy[i] = 0;
        m_LOD[i] = -1;
        m_bInitPacketSent[i] = false;
    }
    m_iTotalSize = 0;
    m_iTotalRecentSize = 0;
    m_iTotalFieldsCount = 0;
    m_iHasBeenReplicated = 0;
    m_iReadWrite = 0;
    m_iSymetrical = 0xD1;
    m_ReadBitStream.m_pData = 0;
    m_ReadBitStream.m_BitOffset = 0;
    m_bFieldMode = 1;
    m_ReplicateMode = 0;
    m_nObjectID = 0xFFFFFFFF;
    m_nNodeID = 0xFF;
    m_CurrentRecentBufferNode = 0;
    m_pRecentPtr = 0;
    m_ForceReliableThisFrame = 0;
    m_bRegisteredWithReplicationManager = false;
    m_nOwnerShipTimeStamp = 0;
}

cReplicatedClass::~cReplicatedClass()
{
    if (m_iHasBeenReplicated & 2)
        FreeReplicationFields();
}

void cReplicatedClass::ResetReplicatedClassForReuse()
{
    if (m_iHasBeenReplicated & 2)
    {
        for (int nField = 0; nField < m_iTotalFieldsCount; ++nField)
        {
            for (int nNode = 0; nNode < 16; ++nNode)
                m_pReplicatedFields[nField].OrInState(sReplicatedField::WriteAlwaysOnce, nNode);
        }
    }
    m_iReadWrite = 0;
    m_ReadBitStream.m_pData = 0;
    m_ReadBitStream.m_BitOffset = 0;
    m_nNodeID = 0xFF;
    m_nObjectID = 0xFFFFFFFF;
    m_nOwnerShipTimeStamp = 0;
    for (int i = 0; i < 16; ++i)
    {
        m_Relevancy[i] = 0;
        m_LOD[i] = -1;
        m_bInitPacketSent[i] = false;
    }
}

// CD2 0x82829E20. The list's push_back needs its body here: LTCG knew that it does not keep its argument's address.
void cReplicatedClass::InitReplicatedClass(void *pData, bool bAddToHash)
{
    Network::g_pReplicationManager->RegisterReplicatedClass(this);
    const SNetworkHeader::etNetworkDataType eType = GetReplicatedObjectType();
    if (eType != SNetworkHeader::eNDT_SteeredCrowd && bAddToHash)
        CNetHashTable::NetObjectIDAdd(m_nObjectID, eType, pData);
}

// An object is replicated for the first time into the scratch buffer, 256 fields and their values, and then gets a buffer
// of its own: its fields and sixteen copies of the values, one for each node.
void cReplicatedClass::BeginInitialReplicationRead(int maxFieldCount)
{
    if (!(m_iHasBeenReplicated & 1))
    {
        unsigned int nMax = maxFieldCount;
        int nBits = 0;
        while (nMax != 0)
        {
            nMax >>= 1;
            ++nBits;
        }
        m_iFieldsBits = nBits;
        m_iHasBeenReplicated |= 1;
    }
}

void cReplicatedClass::BeginInitialReplication(int maxFieldCount)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        m_pReplicatedFields = reinterpret_cast<sReplicatedField *>(m_InitialReplicationScratchBuffer);
        m_pRecentlySent[0] = &m_InitialReplicationScratchBuffer[256 * sizeof(sReplicatedField)];
        for (int nField = 0; nField < 256; ++nField)
        {
            m_pReplicatedFields[nField].m_iRecentOffset = 0xFFFF;
            for (int nNode = 0; nNode < 16; ++nNode)
                m_pReplicatedFields[nField].m_iFieldState[nNode] = 0;
        }
        BeginInitialReplicationRead(maxFieldCount);
        m_iHasBeenReplicated |= 4;
        m_pRecentPtr = m_pRecentlySent[0];
    }
}

void cReplicatedClass::EndInitialReplication()
{
    if (!(m_iHasBeenReplicated & 2))
    {
        unsigned int nRecentSize = m_iTotalRecentSize;
        unsigned int nFieldsSize = m_iTotalFieldsCount * sizeof(sReplicatedField);
        unsigned char *pBuffer = new unsigned char[nRecentSize * 16 + nFieldsSize];
        XMemCpy(pBuffer, m_pReplicatedFields, nFieldsSize);
        unsigned char *pRecent = pBuffer + nFieldsSize;
        const unsigned char *pScratchRecent = m_pRecentlySent[0];
        for (int i = 0; i < 16; ++i)
        {
            m_pRecentlySent[i] = pRecent;
            XMemCpy(pRecent, pScratchRecent, nRecentSize);
            pRecent += nRecentSize;
        }
        m_pReplicatedFields = reinterpret_cast<sReplicatedField *>(pBuffer);
        m_iHasBeenReplicated |= 2;
        m_iHasBeenReplicated ^= 4;
        m_pRecentPtr = m_pRecentlySent[m_CurrentRecentBufferNode];
    }
}

void cReplicatedClass::ReplicateWrite(SNetworkHeader::etPacketType ePacketType, bool bLODReplication)
{
    if (ePacketType == SNetworkHeader::ePT_Update && !(m_iHasBeenReplicated & 2))
        return;
    if (gNetGlobalDataVar.m_nNetworkValid != 0x124 && !cReplaySystemCD2::g_ReplaySystemCD2.IsRecording())
        return;
    if (cReplaySystemCD2::g_ReplaySystemCD2.IsPlaying())
        return;

    m_iReadWrite = 0xC8;
    m_BitStream.ResetForWrite();
    g_pActiveReplicationClass = this;
    SNetworkHeader header(&m_BitStream);
    const SNetworkHeader::etNetworkDataType eType = GetReplicatedObjectType();
    const unsigned int nObjectID = m_nObjectID;
    const unsigned int nNumObjIDBits = GetNumObjectIDBits();
    unsigned int nRoundUpOffset = header.WriteHeader(eType, static_cast<etGameMessageType>(0), ePacketType, nObjectID,
        nNumObjIDBits);
    unsigned int nHeaderEnd = m_BitStream.m_BitOffset;
    m_nNextFieldID = 0;
    if (ePacketType == SNetworkHeader::ePT_Init)
    {
        m_ReplicateMode = 0;
        BeginInitialReplication(GetMaxReplicatedFields());
        SkipDefaultReplicatedFields();
        ReplicateHeaderData();
        ReplicateInitialFields();
        EndInitialReplication();
    }
    else if (bLODReplication)
    {
        m_ReplicateMode = 0;
        if (m_iSymetrical == 0xD1)
            ReplicateFields();
        else
            ReplicateFieldsWrite();
    }
    else
    {
        m_ReplicateMode = 1;
        ReplicateFields();
    }
    if (m_BitStream.m_BitOffset == nHeaderEnd && ePacketType == SNetworkHeader::ePT_Update)
    {
        m_BitStream.m_BitOffset = 0;
    }
    else
    {
        m_BitStream.OverWriteUInt32(3, m_BitStream.ReturnRoundUpBits(), nRoundUpOffset);
        m_BitStream.RoundUp();
    }
    g_pActiveReplicationClass = 0;
}

// CD2 0x8282AF40: as _AllocateUInt32.
void cReplicatedClass::_AllocateUInt8(unsigned char value, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        m_pRecentPtr[m_iTotalSize] = value;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(value));
        UpdateTotalRecentSize(sizeof(value));
    }
    m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset] = value;
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysUInt8(value, field, 0);
}

// CD2 0x8282B038.
void cReplicatedClass::_AllocateUInt8Bits(unsigned char value, int field, unsigned int bits,
    sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        m_pRecentPtr[m_iTotalSize] = value;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(value));
        UpdateTotalRecentSize(sizeof(value));
    }
    m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset] = value;
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysUInt8(value, field, bits, 0);
}

// CD2 0x8282B130: as _AllocateUInt32, in a four-byte slot.
void cReplicatedClass::_AllocateUInt16(unsigned short value, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        *reinterpret_cast<unsigned short *>(&m_pRecentPtr[m_iTotalSize]) = value;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(value));
        UpdateTotalRecentSize(sizeof(value));
    }
    *reinterpret_cast<unsigned short *>(&m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset]) = value;
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysUInt16(value, field, 0);
}

// CD2 0x8282B3B0: the first call allocates the field in the recent buffer; every call records the value there and
// sends it unless the field is being skipped.
void cReplicatedClass::_AllocateUInt32(unsigned int value, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        *reinterpret_cast<unsigned int *>(&m_pRecentPtr[m_iTotalSize]) = value;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(value));
        UpdateTotalRecentSize(sizeof(value));
    }
    *reinterpret_cast<unsigned int *>(&m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset]) = value;
    // CD2 compares the result with 1 (cmplwi 1, beqlr), not with 0.
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysUInt32(value, field, 0);
}

// CD2 0x8282B490.
void cReplicatedClass::_AllocateUInt32Bits(unsigned int value, int field, unsigned int bits,
    sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        *reinterpret_cast<unsigned int *>(&m_pRecentPtr[m_iTotalSize]) = value;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(value));
        UpdateTotalRecentSize(sizeof(value));
    }
    *reinterpret_cast<unsigned int *>(&m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset]) = value;
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysUInt32(value, field, bits, 0);
}

// CD2 0x8282B588: as _AllocateUInt32.
void cReplicatedClass::_AllocateFloat(float val, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        *reinterpret_cast<float *>(&m_pRecentPtr[m_iTotalSize]) = val;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(val));
        UpdateTotalRecentSize(sizeof(val));
    }
    *reinterpret_cast<unsigned int *>(&m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset]) =
        *reinterpret_cast<unsigned int *>(&val);
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysFloat(val, field, 0);
}

// CD2 0x8282B698: the vectors take a whole one in the recent buffer. The total size advances by the size of the encoding
// in bits, as in the reference build (48, 31 and 61 there), rounded up to a multiple of four.
void cReplicatedClass::_Allocate16BitVector3(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        XMemCpy(&m_pRecentPtr[m_iTotalSize], &val, sizeof(val));
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(48);
        UpdateTotalRecentSize(sizeof(val));
    }
    void *pField = &m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset];
    __stvlx(val, pField, 0);
    __stvrx(val, pField, 16);
    if (CheckFieldSkipFlags(field) != true)
        WriteAlways16BitVector3(val, field, 0);
}

// CD2 0x8282B7D8.
void cReplicatedClass::_AllocateOrientation(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        XMemCpy(&m_pRecentPtr[m_iTotalSize], &val, sizeof(val));
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(31);
        UpdateTotalRecentSize(sizeof(val));
    }
    void *pField = &m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset];
    __stvlx(val, pField, 0);
    __stvrx(val, pField, 16);
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysOrientation(val, field, 0);
}

// CD2 0x8282BAA8.
void cReplicatedClass::_AllocateGlobalPosition(__vector4 val, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        XMemCpy(&m_pRecentPtr[m_iTotalSize], &val, sizeof(val));
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(61);
        UpdateTotalRecentSize(sizeof(val));
    }
    void *pField = &m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset];
    __stvlx(val, pField, 0);
    __stvrx(val, pField, 16);
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysGlobalPosition(val, field, 0);
}

// CD2 0x8282BBE8: as _AllocateUInt32, in a four-byte slot.
void cReplicatedClass::_AllocateBool(bool value, int field, sReplicatedField::etReplicatedFieldState state)
{
    if (!(m_iHasBeenReplicated & 2))
    {
        *reinterpret_cast<bool *>(&m_pRecentPtr[m_iTotalSize]) = value;
        m_pReplicatedFields[field].m_iRecentOffset = m_iTotalRecentSize;
        m_pReplicatedFields[field].m_iInitialFieldState = (unsigned char)state;
        UpdateFieldCount(field);
        UpdateTotalSize(sizeof(value));
        UpdateTotalRecentSize(sizeof(value));
    }
    *reinterpret_cast<bool *>(&m_pRecentPtr[m_pReplicatedFields[field].m_iRecentOffset]) = value;
    if (CheckFieldSkipFlags(field) != true)
        WriteAlwaysBool(value, field, 0);
}

bool cReplicatedClass::ReplicateUInt8(unsigned char *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = (unsigned char)m_ReadBitStream.ReadUInt32(8);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteUInt8(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateUInt8(unsigned char *pVal, int field, unsigned int bits)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = (unsigned char)m_ReadBitStream.ReadUInt32(bits);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteUInt8(*pVal, field, bits, 0);
    }
    return true;
}

// CD2 0x8282BDF0 to 0x8282C0D0: the 32-bit scalar fields, read from the stream in their bit width (or the caller's).
bool cReplicatedClass::ReplicateInt(int *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = m_ReadBitStream.ReadUInt32(32);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteInt(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateUInt16(unsigned short *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = (unsigned short)m_ReadBitStream.ReadUInt32(16);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteUInt16(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateUInt16(unsigned short *pVal, int field, unsigned int bits)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = (unsigned short)m_ReadBitStream.ReadUInt32(bits);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteUInt16(*pVal, field, bits, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateUInt32(unsigned int *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = m_ReadBitStream.ReadUInt32(32);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteUInt32(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateUInt32(unsigned int *pVal, int field, unsigned int bits)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = m_ReadBitStream.ReadUInt32(bits);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteUInt32(*pVal, field, bits, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateFloat(float *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            // The bits go straight to memory (CD2 stores the read word with stw, no float register).
            *reinterpret_cast<unsigned int *>(pVal) = m_ReadBitStream.ReadUInt32(32);
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteFloat(*pVal, field, 0);
    }
    return true;
}

// CD2 0x8282C160, 0x8282C1F8 and 0x8282C290: ReplicateGlobalPosition's pattern for the other vector encodings.
bool cReplicatedClass::Replicate16BitVector3(__vector4 *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            Fun_Runtime::Vec3 vVal = m_ReadBitStream.Read16BitVector3();
            *pVal = vVal.v;
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        Write16BitVector3(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateOrientation(__vector4 *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            Fun_Runtime::Vec3 vVal = m_ReadBitStream.ReadOrientation();
            *pVal = vVal.v;
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteOrientation(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateFlatOrientation(__vector4 *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            Fun_Runtime::Vec3 vVal = m_ReadBitStream.ReadFlatOrientation();
            *pVal = vVal.v;
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteFlatOrientation(*pVal, field, 0);
    }
    return true;
}

// CD2 0x8282C328: on a read pass, the field is read only when it is the next one in the stream; otherwise the bits just
// read are given back. A write pass sends the vector.
bool cReplicatedClass::ReplicateGlobalPosition(__vector4 *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            Fun_Runtime::Vec3 vPos = m_ReadBitStream.ReadGlobalPosition();
            *pVal = vPos.v;
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteGlobalPosition(*pVal, field, 0);
    }
    return true;
}

bool cReplicatedClass::ReplicateBool(bool *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            *pVal = ReadBool();
        }
        else
        {
            RestoreField();
            return false;
        }
    }
    else
    {
        WriteBool(*pVal, field, 0);
    }
    return true;
}

void cReplicatedClass::WriteUInt8(unsigned char val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    __dcbt(0, &rField);
    __dcbt(128, &rField);
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned char *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<unsigned char *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt8(val, field, pszField);
    }
}

void cReplicatedClass::WriteUInt8(unsigned char val, int field, unsigned int bits, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned char *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<unsigned char *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt8(val, field, bits, pszField);
    }
}

void cReplicatedClass::WriteInt(int val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<int *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<int *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt32(val, field, pszField);
    }
}

void cReplicatedClass::WriteUInt16(unsigned short val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned short *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<unsigned short *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt16(val, field, pszField);
    }
}

void cReplicatedClass::WriteUInt16(unsigned short val, int field, unsigned int bits, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned short *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<unsigned short *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt32(val, field, bits, pszField);
    }
}

void cReplicatedClass::WriteUInt32(unsigned int val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned int *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<unsigned int *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt32(val, field, pszField);
    }
}

void cReplicatedClass::WriteUInt32(unsigned int val, int field, unsigned int bits, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned int *>(&pRecent[nOffset]) != val)
    {
        *reinterpret_cast<unsigned int *>(&pRecent[nOffset]) = val;
        WriteAlwaysUInt32(val, field, bits, pszField);
    }
}

void cReplicatedClass::WriteFloat(float val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    if (CheckFieldAlwaysFlags(field) == true || *reinterpret_cast<unsigned int *>(&pRecent[nOffset]) != *reinterpret_cast<unsigned int *>(&val))
    {
        *reinterpret_cast<unsigned int *>(&pRecent[nOffset]) = *reinterpret_cast<unsigned int *>(&val);
        WriteAlwaysFloat(val, field, pszField);
    }
}

bool cReplicatedClass::GetRecentValueXMVECTOR(int nNode, int field, __vector4 &vOut)
{
    if (m_iHasBeenReplicated & 2)
    {
        int nCurrentNode = m_CurrentRecentBufferNode;
        SetRecentBufferNode(nNode);
        vOut = __loadunalignedvector(&GetRecent()[m_pReplicatedFields[field].m_iRecentOffset]);
        SetRecentBufferNode(nCurrentNode);
        return true;
    }
    return false;
}

bool cReplicatedClass::GetRecentValueUInt32(int nNode, int field, unsigned int &nOut)
{
    if (m_iHasBeenReplicated & 2)
    {
        int nCurrentNode = m_CurrentRecentBufferNode;
        SetRecentBufferNode(nNode);
        nOut = *reinterpret_cast<unsigned int *>(&GetRecent()[m_pReplicatedFields[field].m_iRecentOffset]);
        SetRecentBufferNode(nCurrentNode);
        return true;
    }
    return false;
}

void cReplicatedClass::Write16BitVector3(__vector4 val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    void *pField = &pRecent[nOffset];
    unsigned int nCR;
    val = __vrlimi(val, __vzero(), 1, 0);
    __vector4 vRecent = __vrlimi(XMLoadVector4(pField), __vzero(), 1, 0);
    __vcmpeqfpR(vRecent, val, &nCR);
    if (CheckFieldAlwaysFlags(field) == true || !(nCR & 0x80))
    {
        XMStoreVector4(pField, val);
        WriteAlways16BitVector3(val, field, pszField);
    }
}

void cReplicatedClass::WriteOrientation(__vector4 val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    void *pField = &pRecent[nOffset];
    unsigned int nCR;
    __vcmpeqfpR(XMLoadVector4(pField), val, &nCR);
    if (CheckFieldAlwaysFlags(field) == true || !(nCR & 0x80))
    {
        XMStoreVector4(pField, val);
        WriteAlwaysOrientation(val, field, pszField);
    }
}

void cReplicatedClass::WriteFlatOrientation(__vector4 val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    void *pField = &pRecent[nOffset];
    unsigned int nCR;
    __vcmpeqfpR(XMLoadVector4(pField), val, &nCR);
    if (CheckFieldAlwaysFlags(field) == true || !(nCR & 0x80))
    {
        XMStoreVector4(pField, val);
        WriteAlwaysFlatOrientation(val, field, pszField);
    }
}

void cReplicatedClass::WriteGlobalPosition(__vector4 val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    void *pField = &pRecent[nOffset];
    unsigned int nCR;
    __vcmpeqfpR(XMLoadVector4(pField), val, &nCR);
    if (CheckFieldAlwaysFlags(field) == true || !(nCR & 0x80))
    {
        XMStoreVector4(pField, val);
        WriteAlwaysGlobalPosition(val, field, pszField);
    }
}

void cReplicatedClass::WriteBool(bool val, int field, char *pszField)
{
    unsigned char *pRecent = GetRecent();
    sReplicatedField &rField = m_pReplicatedFields[field];
    int nOffset = rField.m_iRecentOffset;
    if (CheckFieldSkipFlags(field))
        return;
    if (m_ReplicateMode && !(rField.m_iInitialFieldState & sReplicatedField::WriteFastOnChange))
        return;
    // CD2 reads the recorded value before the state flags.
    bool bRecent = *reinterpret_cast<bool *>(&pRecent[nOffset]);
    if (CheckFieldAlwaysFlags(field) == true || bRecent != val)
    {
        *reinterpret_cast<bool *>(&pRecent[nOffset]) = val;
        WriteAlwaysBool(val, field, pszField);
    }
}

void cReplicatedClass::WriteAlwaysUInt8(unsigned char val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteUInt32(8, val);
}

void cReplicatedClass::WriteAlwaysUInt8(unsigned char val, int field, unsigned int bits, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteUInt32(bits, val);
}

void cReplicatedClass::WriteAlwaysUInt16(unsigned short val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteUInt32(16, val);
}

void cReplicatedClass::WriteAlwaysUInt32(unsigned int val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteUInt32(32, val);
}

void cReplicatedClass::WriteAlwaysUInt32(unsigned int val, int field, unsigned int bits, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteUInt32(bits, val);
}

void cReplicatedClass::WriteAlwaysFloat(float val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteUInt32(32, *reinterpret_cast<unsigned int *>(&val));
}

void cReplicatedClass::WriteAlways16BitVector3(__vector4 val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.Write16BitVector3(val);
}

void cReplicatedClass::WriteAlwaysOrientation(__vector4 val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteOrientation(val);
}

void cReplicatedClass::WriteAlwaysFlatOrientation(__vector4 val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteFlatOrientation(val);
}

void cReplicatedClass::WriteAlwaysGlobalPosition(__vector4 val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    m_BitStream.WriteGlobalPosition(val);
}

void cReplicatedClass::WriteAlwaysBool(bool val, int field, char *pszField)
{
    DoReliableFlagCheck(field);
    WriteAlwaysField(field, 0);
    if (!val)
        m_BitStream.WriteUInt32(1, 0);
    else
        m_BitStream.WriteUInt32(1, 1);
}

void cReplicatedClass::WriteAlwaysField(int field, char *pszField)
{
    if (m_bFieldMode == 1)
    {
        DoReliableFlagCheck(field);
        m_BitStream.WriteUInt32(m_iFieldsBits, field);
    }
    else
    {
        int nSkipped = field - m_nNextFieldID;
        for (int i = 0; i < nSkipped; ++i)
            m_BitStream.WriteUInt32(1, 0);
        m_BitStream.WriteUInt32(1, 1);
        m_nNextFieldID = field + 1;
    }
}

unsigned int cReplicatedClass::ReadField(unsigned int nExpectedField)
{
    if (m_bFieldMode == 1)
    {
        if (m_ReadBitStream.m_BitOffset + m_iFieldsBits > m_ReadBitStream.m_TotalBits)
        {
            m_ReadBitStream.m_BitOffset += m_iFieldsBits;
            return 0xF1E7DBAD;
        }
        return m_ReadBitStream.ReadUInt32(m_iFieldsBits);
    }
    ++m_nNextFieldID;
    if (m_ReadBitStream.m_BitOffset + 1 > m_ReadBitStream.m_TotalBits)
        return 0xF1E7DBAD;
    if (m_ReadBitStream.ReadUInt32(1) == 0)
        return 0xF1E7DBAD;
    return nExpectedField;
}

void cReplicatedClass::SetFieldStateForAllNodes(int field)
{
    for (int i = 0; i < 16; ++i)
    {
        if (i != Network::RetLocalNodeID() && Network::g_NetP2P.IsValidNode(i))
            SetFieldStateForNode(i, sReplicatedField::WriteAlwaysOnce, field);
    }
}

void cReplicatedClass::CalculateLOD(int nNodeID)
{
    m_LOD[nNodeID] = STATIC_NET_LOD_HACK;
}

unsigned int SNetworkHeader::WriteHeader(etNetworkDataType dataType, etGameMessageType messageType,
    etPacketType packetType, unsigned int objectID, unsigned int nNumObjIDBits)
{
    if (dataType != eNDT_Invalid)
    {
        // The bits are counted field by field in one local: with constants in their place c2 orders the operands of
        // the shifts and ors differently (docs/matching-notes.md, "Locals decide operand order").
        unsigned int nHeaderBits = 5;
        unsigned int nRoundUpOffset = pStream->m_BitOffset + nHeaderBits;
        nHeaderBits += 3;
        unsigned int nHeader = (packetType << nHeaderBits) | dataType;
        nHeaderBits += 1;
        if (nNumObjIDBits + nHeaderBits <= 32)
        {
            pStream->WriteUInt32(nNumObjIDBits + nHeaderBits, (objectID << nHeaderBits) | nHeader);
        }
        else
        {
            pStream->WriteUInt32(nHeaderBits, nHeader);
            pStream->WriteUInt32(nNumObjIDBits, objectID);
        }
        return nRoundUpOffset;
    }
    unsigned int nHeaderBits = 11;
    unsigned int nHeader = (messageType << 5) | dataType;
    pStream->WriteUInt32(nHeaderBits, nHeader);
    return 0;
}

unsigned int SNetworkHeader::WriteHeader(etNetworkDataType dataType, etGameMessageType messageType,
    etPacketType packetType)
{
    if (dataType != eNDT_Invalid)
    {
        unsigned int nRoundUpOffset = pStream->m_BitOffset + 5;
        pStream->WriteUInt32(9, (packetType << 8) | dataType);
        return nRoundUpOffset;
    }
    pStream->WriteUInt32(11, (messageType << 5) | dataType);
    return 0;
}
