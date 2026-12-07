// STAND-IN: RuffKing's SBitStream (NetBitstreamCD2.h), 0x10 bytes. CD2 inlines the word writers into their callers;
// cDynamicPickup::ReplicateHeaderData (0x8270AF18) writes a vector3 and a timestamp through them. The bodies below
// reproduce that inlined code: write at the current bit offset, advancing by the written width.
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

    void WriteUInt32(unsigned int val)
    {
        unsigned int nBit = m_BitOffset & 31;
        unsigned int nWord = m_BitOffset >> 5;
        m_BitOffset += 32;
        m_pData[nWord] = m_pData[nWord] | (val << nBit);
        m_pData[nWord + 1] = val >> (32 - nBit);
    }

    void WriteXMVECTOR3(const __vector4 &val)
    {
        const unsigned int *pVal = val.u;
        unsigned int nBit = m_BitOffset & 31;
        unsigned int *pWord = m_pData + (m_BitOffset >> 5);
        m_BitOffset += 96;
        pWord[4] = 0;
        pWord[0] = pWord[0] | (pVal[0] << nBit);
        pWord[1] = (pVal[0] >> (32 - nBit)) | (pVal[1] << nBit);
        pWord[2] = (pVal[1] >> (32 - nBit)) | (pVal[2] << nBit);
        pWord[3] = pVal[2] >> (32 - nBit);
    }
};
#endif
