// PHYSICS::cCustomMaterial (Crackdown 2): names, base and layout from RuffKing's and Burn's PDBs (12 bytes).
// CD2's cVehicle::CalcHitMaterial (0x826D1748) stores its byte filter index at +8, the audio and physics references as
// halfwords at +6 and +4, and the filter word at 0.
#ifndef PHYSICS_CCUSTOMMATERIAL_H
#define PHYSICS_CCUSTOMMATERIAL_H

#include "cd2/layout.h"
#include "Havok/hkMeshMaterial.h"

namespace PHYSICS
{
    class cCustomMaterial : public hkMeshMaterial
    {
    public:
        unsigned short m_PhysicsCollisionRef;   // 0x4
        unsigned short m_AudioCollisionRef;     // 0x6
        unsigned char m_nCollisionFilterIndex;  // 0x8
        unsigned char pad1;                     // 0x9
        unsigned char pad2;                     // 0xA
        unsigned char pad3;                     // 0xB

        CD2_LAYOUT_CHECKS(cCustomMaterial,
            CD2_SIZE(cCustomMaterial, 0xC)
            CD2_OFFSET(cCustomMaterial, m_PhysicsCollisionRef, 4)
            CD2_OFFSET(cCustomMaterial, m_nCollisionFilterIndex, 8))
    };
}

#endif // PHYSICS_CCUSTOMMATERIAL_H
