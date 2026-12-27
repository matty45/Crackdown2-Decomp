// src/Network/NetBitstreamCD2.cpp
//
// RuffKing's NetBitstreamCD2 object: SBitStream, the network bit stream. CD2's object is 0x82817F80..0x82818B50
// (config/splits.txt). RuffKing defines the writers out of line; CD2 expands WriteXMVECTOR3, WriteUInt32 and WriteBool
// into every caller (config/expanded_functions.txt), which LTCG does with another object's body only when that object was
// compiled /Ob2 (config/file_flags.txt). Its matched functions are listed in config/matched_functions.json.

#include "network/SBitStream.h"
#include "fun_runtime/maths.h"
#include <xnamath.h>

namespace
{
    // Ours: two packed half floats, as the word the stream holds and as the halves themselves.
    union SHalfPair
    {
        unsigned int m_nWord;
        unsigned short m_aHalves[2];
    };
}

// Rounds the bit offset up to a whole byte, then puts the bytes of the last, partly filled word in network order.
void SBitStream::RoundUp()
{
    m_BitOffset = (m_BitOffset + 7) & ~7;
    PackUnpackBigEndian(SizeInBytes());
}

// Writes the value's low numBits bits at the current bit offset and advances it past them.
void SBitStream::WriteUInt32(unsigned int numBits, unsigned int val)
{
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += numBits;
    val = (val << (32 - numBits)) >> (32 - numBits);
    m_pData[nWord] = m_pData[nWord] | (val << nBit);
    m_pData[nWord + 1] = val >> (32 - nBit);
}

// Writes one bit at the current bit offset and advances it past it. The next word starts afresh, as after the counted
// WriteUInt32.
void SBitStream::WriteBool(bool val)
{
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += 1;
    m_pData[nWord] = m_pData[nWord] | ((val & 1) << nBit);
    m_pData[nWord + 1] = 0;
}

// Replaces the numBits bits at the given offset with the value's low ones; the stream grows if they end past its end.
void SBitStream::OverWriteUInt32(unsigned int numBits, unsigned int val, unsigned int offset)
{
    unsigned int nWord = offset >> 5;
    unsigned int nBit = offset & 31;
    if (offset + numBits > m_BitOffset)
        m_BitOffset = offset + numBits;
    val = (val << (32 - numBits)) >> (32 - numBits);
    if (nBit + numBits <= 32)
    {
        unsigned int nMask = 0xFFFFFFFF >> (32 - numBits);
        m_pData[nWord] = (m_pData[nWord] & ~(nMask << nBit)) | (val << nBit);
    }
    else
    {
        unsigned int nMask = 0xFFFFFFFF >> (32 - numBits);
        unsigned int nLow = (m_pData[nWord] & ~(nMask << nBit)) | (val << nBit);
        unsigned int nHigh = (m_pData[nWord + 1] & ~(nMask >> (32 - nBit))) | (val >> (32 - nBit));
        m_pData[nWord] = nLow;
        m_pData[nWord + 1] = nHigh;
    }
}

// Writes the vector's four words at the current bit offset and advances it by 128.
void SBitStream::WriteXMVECTOR(__vector4 val)
{
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += 128;
    unsigned int *pWord = m_pData + nWord;
    pWord[0] = pWord[0] | (val.u[0] << nBit);
    pWord[1] = (val.u[0] >> (32 - nBit)) | (val.u[1] << nBit);
    pWord[2] = (val.u[1] >> (32 - nBit)) | (val.u[2] << nBit);
    pWord[3] = (val.u[2] >> (32 - nBit)) | (val.u[3] << nBit);
    pWord[4] = val.u[3] >> (32 - nBit);
}

// Writes the vector's x, y and z at the current bit offset and advances it by 96. The three words are read before the
// first write to the stream: an expansion then reads them straight from the caller's vector, as CD2's do
// (cDynamicPickup::ReplicateHeaderData, 0x8270AF18), where reading them in between makes c2 copy the vector first.
void SBitStream::WriteXMVECTOR3(__vector4 val)
{
    unsigned int nX = val.u[0];
    unsigned int nY = val.u[1];
    unsigned int nZ = val.u[2];
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += 96;
    unsigned int *pWord = m_pData + nWord;
    pWord[4] = 0;
    pWord[0] = pWord[0] | (nX << nBit);
    pWord[1] = (nX >> (32 - nBit)) | (nY << nBit);
    pWord[2] = (nY >> (32 - nBit)) | (nZ << nBit);
    pWord[3] = nZ >> (32 - nBit);
}

// Writes the vector's x, y and z as half floats at the current bit offset and advances it by 48.
void SBitStream::Write16BitVector3(__vector4 val)
{
    __vector4 vPacked = __vspltisw(0);
    vPacked = __vpkd3d(vPacked, val, VPACK_FLOAT16_4, VPACK_64LO, 0);
    SHalfPair vLast;
    vLast.m_nWord = vPacked.u[3];
    vLast.m_aHalves[1] = vLast.m_aHalves[0];
    vLast.m_aHalves[0] = 0;
    unsigned int nBit = m_BitOffset & 31;
    unsigned int nWord = m_BitOffset >> 5;
    m_BitOffset += 48;
    unsigned int *pWord = m_pData + nWord;
    pWord[3] = 0;
    pWord[0] = pWord[0] | (vPacked.u[2] << nBit);
    pWord[1] = (vPacked.u[2] >> (32 - nBit)) | (vLast.m_nWord << nBit);
    pWord[2] = vLast.m_nWord >> (32 - nBit);
}

// Writes the normalised quaternion's three smaller components in 10 bits each, then the sign of the largest one and which
// it is, 33 bits in all.
void SBitStream::WriteOrientation(__vector4 val)
{
    val = XMVectorScale(val, 1.0f / sqrtf(val.x * val.x + val.y * val.y + val.z * val.z + val.w * val.w));
    unsigned int nLargest;
    if (fabsf(val.x) > fabsf(val.y))
    {
        if (fabsf(val.x) > fabsf(val.z))
            nLargest = fabsf(val.x) > fabsf(val.w) ? 0 : 3;
        else
            nLargest = fabsf(val.z) > fabsf(val.w) ? 2 : 3;
    }
    else
    {
        if (fabsf(val.y) > fabsf(val.z))
            nLargest = fabsf(val.y) > fabsf(val.w) ? 1 : 3;
        else
            nLargest = fabsf(val.z) > fabsf(val.w) ? 2 : 3;
    }
    float fTemp;
    switch (nLargest)
    {
    case 0:
        fTemp = val.w;
        val.w = val.x;
        val.x = fTemp;
        break;
    case 1:
        fTemp = val.w;
        val.w = val.y;
        val.y = fTemp;
        break;
    case 2:
        fTemp = val.w;
        val.w = val.z;
        val.z = fTemp;
        break;
    }
    unsigned int nX = static_cast<int>(val.x * 511.0f) & 0x3FF;
    unsigned int nY = static_cast<int>(val.y * 511.0f) & 0x3FF;
    unsigned int nZ = static_cast<int>(val.z * 511.0f) & 0x3FF;
    unsigned int nSign = val.w < 0.0f ? 1 : 0;
    WriteUInt32(10, nX);
    WriteUInt32(10, nY);
    WriteUInt32(10, nZ);
    WriteUInt32(1, nSign);
    WriteUInt32(2, nLargest);
}

// Writes the angle of a turn about the y axis in 10 bits, 512 of which are a full circle.
void SBitStream::WriteFlatOrientation(__vector4 val)
{
    float fSinAngle = asinf(val.y) * 2.0f;
    float fCosAngle = acosf(val.w) * 2.0f;
    float fAngle = fSinAngle > 0.0f ? fCosAngle : -fCosAngle;
    WriteUInt32(10, Fun_Runtime::Clamp(static_cast<int>((fAngle * (1.0f / 6.28318531f) + 1.0f) * 512.0f), 0, 1024));
}

// Writes a position's x, y and z, taken from the world's corner, in 21, 19 and 21 bits of 1/256.
void SBitStream::WriteGlobalPosition(__vector4 val)
{
    __vector4 vOrigin;
    vOrigin.x = -500.0f;
    vOrigin.y = -500.0f;
    vOrigin.z = -4500.0f;
    val = __vsubfp(val, vOrigin);
    val.x = Fun_Runtime::fMin(Fun_Runtime::fMax(val.x, 0.0f), 8191.0f);
    val.y = Fun_Runtime::fMin(Fun_Runtime::fMax(val.y, 0.0f), 2047.0f);
    val.z = Fun_Runtime::fMin(Fun_Runtime::fMax(val.z, 0.0f), 8191.0f);
    unsigned int nX = Fun_Runtime::Clamp(static_cast<int>(val.x * 256.0f), 0, (1 << 21) - 1);
    unsigned int nY = Fun_Runtime::Clamp(static_cast<int>(val.y * 256.0f), 0, (1 << 19) - 1);
    unsigned int nZ = Fun_Runtime::Clamp(static_cast<int>(val.z * 256.0f), 0, (1 << 21) - 1);
    WriteUInt32(21, nX);
    WriteUInt32(19, nY);
    WriteUInt32(21, nZ);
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

// Reads what WriteXMVECTOR3 writes.
Fun_Runtime::Vec3 SBitStream::ReadXMVECTOR3()
{
    __vector4 vResult;
    unsigned int nBit = m_BitOffset & 31;
    const unsigned int *pWord = m_pData + (m_BitOffset >> 5);
    m_BitOffset += 96;
    vResult.u[0] = (pWord[0] >> nBit) | (pWord[1] << (32 - nBit));
    vResult.u[1] = (pWord[1] >> nBit) | (pWord[2] << (32 - nBit));
    vResult.u[2] = (pWord[2] >> nBit) | (pWord[3] << (32 - nBit));
    vResult.u[3] = 0;
    return vResult;
}

// Reads what Write16BitVector3 writes.
Fun_Runtime::Vec3 SBitStream::Read16BitVector3()
{
    __vector4 vPacked;
    unsigned int nBit = m_BitOffset & 31;
    const unsigned int *pWord = m_pData + (m_BitOffset >> 5);
    m_BitOffset += 48;
    vPacked.u[0] = 0;
    vPacked.u[1] = 0;
    vPacked.u[2] = (pWord[0] >> nBit) | (pWord[1] << (32 - nBit));
    vPacked.u[3] = (pWord[1] >> nBit) | (pWord[2] << (32 - nBit));
    SHalfPair &rLast = reinterpret_cast<SHalfPair &>(vPacked.u[3]);
    rLast.m_aHalves[0] = rLast.m_aHalves[1];
    rLast.m_aHalves[1] = 0;
    __vector4 vResult = __vupkd3d(vPacked, VPACK_FLOAT16_4);
    vResult.w = 0.0f;
    return vResult;
}

// Reads what WriteOrientation writes.
Fun_Runtime::Vec3 SBitStream::ReadOrientation()
{
    int nX = ReadUInt32(10);
    int nY = ReadUInt32(10);
    int nZ = ReadUInt32(10);
    int nSign = ReadUInt32(1);
    unsigned int nLargest = ReadUInt32(2);
    __vector4 vResult;
    vResult.x = static_cast<float>((nX << 22) >> 22) * (1.0f / 511.0f);
    vResult.y = static_cast<float>((nY << 22) >> 22) * (1.0f / 511.0f);
    vResult.z = static_cast<float>((nZ << 22) >> 22) * (1.0f / 511.0f);
    float fLengthSq = vResult.x * vResult.x + vResult.y * vResult.y + vResult.z * vResult.z;
    float fRest = 1.0f - fLengthSq;
    vResult.w = fRest > 0.0f ? sqrtf(fRest) : 0.0f;
    if (nSign)
        vResult.w *= -1.0f;
    vResult = XMVectorScale(vResult, 1.0f / sqrtf(vResult.w * vResult.w + fLengthSq));
    float fTemp;
    switch (nLargest)
    {
    case 0:
        fTemp = vResult.w;
        vResult.w = vResult.x;
        vResult.x = fTemp;
        break;
    case 1:
        fTemp = vResult.w;
        vResult.w = vResult.y;
        vResult.y = fTemp;
        break;
    case 2:
        fTemp = vResult.w;
        vResult.w = vResult.z;
        vResult.z = fTemp;
        break;
    }
    return vResult;
}

// Reads what WriteFlatOrientation writes.
Fun_Runtime::Vec3 SBitStream::ReadFlatOrientation()
{
    __vector4 vResult;
    vResult.x = 0.0f;
    vResult.z = 0.0f;
    int nAngle = ReadUInt32(10);
    float fAngle = (static_cast<float>(nAngle) * (1.0f / 512.0f) - 1.0f) * 6.28318531f;
    float fHalfAngle = fAngle * 0.5f;
    vResult.y = sinf(fHalfAngle);
    vResult.w = cosf(fHalfAngle);
    float fLengthSq = vResult.x * vResult.x + vResult.y * vResult.y + vResult.z * vResult.z;
    fLengthSq += vResult.w * vResult.w;
    return XMVectorScale(vResult, 1.0f / sqrtf(fLengthSq));
}

// Reads what WriteGlobalPosition writes.
Fun_Runtime::Vec3 SBitStream::ReadGlobalPosition()
{
    __vector4 vOrigin;
    vOrigin.x = -500.0f;
    vOrigin.y = -500.0f;
    vOrigin.z = -4500.0f;
    __vector4 vResult;
    int nX = ReadUInt32(21);
    int nY = ReadUInt32(19);
    int nZ = ReadUInt32(21);
    vResult.x = static_cast<float>(nX) * (1.0f / 256.0f);
    vResult.y = static_cast<float>(nY) * (1.0f / 256.0f);
    vResult.z = static_cast<float>(nZ) * (1.0f / 256.0f);
    vResult = __vaddfp(vResult, vOrigin);
    vResult.w = 0.0f;
    return vResult;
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
