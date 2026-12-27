// STAND-IN: RuffKing's SBitStream (NetBitstreamCD2.h), 0x10 bytes. Its writers are out of line, as RuffKing's; CD2
// expands them into their callers (cDynamicPickup::ReplicateHeaderData, 0x8270AF18, writes a vector3 and a timestamp).
#ifndef CD2_NETWORK_SBITSTREAM_H
#define CD2_NETWORK_SBITSTREAM_H
#include <ppcintrinsics.h>
#include "fun_runtime/vec3.h"
struct SBitStream
{
    unsigned int *m_pData;                              // 0x0
    unsigned int m_BitOffset;                           // 0x4
    unsigned int m_TotalBits;                           // 0x8
    unsigned int m_BitStreamWriteSize;                  // 0xC

    // Reference name (NetBitstreamCD2.h, where it returns a __vector4). CD2 0x82818A58 returns its result through a
    // hidden pointer (cReplicatedClass::ReplicateGlobalPosition, 0x8282C328, passes a stack slot in r3), so a class: the
    // Vec3.
    Fun_Runtime::Vec3 ReadGlobalPosition();
    // Reference names, returned the same way: CD2 0x828188C0, 0x8220D7A0 and 0x82818960, the readers of
    // cReplicatedClass's Replicate16BitVector3, ReplicateOrientation and ReplicateFlatOrientation.
    Fun_Runtime::Vec3 ReadXMVECTOR3();
    Fun_Runtime::Vec3 Read16BitVector3();
    Fun_Runtime::Vec3 ReadOrientation();
    Fun_Runtime::Vec3 ReadFlatOrientation();

    // Ours: a word of the stream and its bytes.
    union SWordBytes
    {
        unsigned int m_nWord;
        unsigned char m_aBytes[4];
    };
    // RuffKing's names, expanded into RoundUp (0x82817F80): the size of what is written so far, and the byte order of the
    // last word when it is only partly filled.
    unsigned int SizeInBytes() const { return m_BitOffset >> 3; }
    void PackUnpackBigEndian(unsigned int nBytes)
    {
        SWordBytes &rLast = reinterpret_cast<SWordBytes &>(m_pData[nBytes >> 2]);
        if (nBytes & 3)
        {
            unsigned char ucByte0 = rLast.m_aBytes[0];
            unsigned char ucByte1 = rLast.m_aBytes[1];
            rLast.m_aBytes[0] = rLast.m_aBytes[3];
            rLast.m_aBytes[1] = rLast.m_aBytes[2];
            rLast.m_aBytes[2] = ucByte1;
            rLast.m_aBytes[3] = ucByte0;
        }
    }
    // What RuffKing's constructor for a stream to write does, as a member function (the name is ours): CD2's
    // m_BitStream is initialised in its data, so its class has no constructor. CD2 expands it into cReplicationManager's
    // senders (SendTermPacket, 0x82814D20).
    void InitForWrite(unsigned int *pData, unsigned int nSize)
    {
        m_pData = pData;
        m_BitOffset = 0;
        m_BitStreamWriteSize = nSize * 8;
        m_TotalBits = 0xFFFFFFFF;
        ClearBuffer();
    }
    // RuffKing's names, expanded into cReplicatedClass::ReplicateWrite (0x82829EB0): the stream starts afresh, and the
    // bits that are missing to a whole byte.
    void ClearBuffer() { m_pData[0] = 0; }
    void ResetForWrite()
    {
        m_BitOffset = 0;
        ClearBuffer();
    }
    unsigned int ReturnRoundUpBits() const
    {
        unsigned int nBits = m_BitOffset & 7;
        if (nBits)
            nBits = 8 - nBits;
        return nBits;
    }
    void RoundUp();
    void OverWriteUInt32(unsigned int numBits, unsigned int val, unsigned int offset);

    // RuffKing's out-of-line writers (src/Network/NetBitstreamCD2.cpp); CD2 expands them into their callers.
    void WriteUInt32(unsigned int val);
    void WriteUInt32(unsigned int numBits, unsigned int val);
    void WriteBool(bool val);
    void WriteXMVECTOR(__vector4 val);
    void WriteXMVECTOR3(__vector4 val);
    // RuffKing's names; CD2 0x82818068 (expanded into WriteAlways16BitVector3), 0x828180E8, 0x828183B8 and 0x828184D8.
    void Write16BitVector3(__vector4 val);
    void WriteOrientation(__vector4 val);
    void WriteFlatOrientation(__vector4 val);
    void WriteGlobalPosition(__vector4 val);

    unsigned int ReadUInt32(unsigned int numBits);
};
#endif
