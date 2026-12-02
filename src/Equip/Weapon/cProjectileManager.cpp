// Equip/Weapon/cProjectileManager.cpp: RuffKing's Libraries/Shared/Equipment/Weapon/cProjectileManager.cpp.
// Its text range and the evidence for it are in config/splits.txt; its own functions are not written yet.

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "Projectile/cProjectile.h"

namespace Projectile
{
    void cProjectilePool::AddProjectile(cProjectile *pProjectile)
    {
        InitProjectileNode(&pProjectile->m_node);
        m_array[m_index] = pProjectile;
        unsigned int capacity = m_capacity;
        unsigned int next = m_index + 1;
        --m_count;
        m_index = next;
        if (next >= capacity)
            m_index = 0;
    }
}