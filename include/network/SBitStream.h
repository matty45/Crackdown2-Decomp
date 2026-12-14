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

    // RuffKing's out-of-line writers (src/Network/NetBitstreamCD2.cpp); CD2 expands them into their callers.
    void WriteUInt32(unsigned int val);
    void WriteXMVECTOR3(__vector4 val);

    unsigned int ReadUInt32(unsigned int numBits);
};
#endif
