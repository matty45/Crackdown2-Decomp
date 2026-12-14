// src/Network/NetBitstreamCD2.cpp
//
// RuffKing's NetBitstreamCD2 object: SBitStream, the network bit stream. CD2's object is 0x82817FD0..0x82818B50
// (config/splits.txt). RuffKing defines the writers out of line; CD2 expands WriteXMVECTOR3 and WriteUInt32 into every
// caller (config/expanded_functions.txt), which LTCG does with another object's body only when that object was compiled
// /Ob2 (config/file_flags.txt). Its matched functions are listed in config/matched_functions.json.

#include "network/SBitStream.h"

// Writes the vector's x, y and z at the current bit offset and advances it by 96.
void SBitStream::WriteXMVECTOR3(__vector4 val)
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

// Reads numBits bits at the current bit offset and advances it past them.
unsigned int SBitStream::ReadUInt32(unsigned int numBits)
{
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += numBits;
    if (nBit + numBits <= 32)
        return (m_pData[nWord] << (32 - nBit - numBits)) >> (32 - numBits);
    return ((m_pData[nWord + 1] << (64 - nBit - numBits)) >> (32 - numBits)) | (m_pData[nWord] >> nBit);
}

// Writes the value at the current bit offset and advances it by 32 (last in RuffKing's object).
void SBitStream::WriteUInt32(unsigned int val)
{
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += 32;
    m_pData[nWord] = m_pData[nWord] | (val << nBit);
    m_pData[nWord + 1] = val >> (32 - nBit);
}
