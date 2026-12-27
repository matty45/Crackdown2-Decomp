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

        // Inline in both reference builds; CD2's copy (0x82460CB8) clears every field.
        cCustomMaterial()
            : m_PhysicsCollisionRef(0), m_AudioCollisionRef(0), m_nCollisionFilterIndex(0), pad1(0), pad2(0), pad3(0)
        {
            m_filterInfo = 0;
        }

        CD2_LAYOUT_CHECKS(cCustomMaterial,
            CD2_SIZE(cCustomMaterial, 0xC)
            CD2_OFFSET(cCustomMaterial, m_PhysicsCollisionRef, 4)
            CD2_OFFSET(cCustomMaterial, m_nCollisionFilterIndex, 8))
    };

    // RuffKing's and Burn's names. cRayCast::FillInResults gives the first for an entity without a body and the second for a
    // phantom, as RuffKing's does; CD2 0x832B73A8 and 0x83065580.
    extern cCustomMaterial DEFAULT_MATERIAL;
    extern cCustomMaterial TORSO_MATERIAL;
}

#endif // PHYSICS_CCUSTOMMATERIAL_H
