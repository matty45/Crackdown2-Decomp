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
#include <string.h>

namespace Projectile
{
    // Name ours: frees every projectile back into the ring (CD2 0x8262F858).
    void cProjectilePool::Reset()
    {
        if (m_count <= 0)
            return;

        unsigned char freeFlags[300];
        memset(freeFlags, 1, sizeof(freeFlags));

        cProjectile **ppFree = m_freeArray;
        for (int nRemaining = 300; nRemaining != 0; --nRemaining)
        {
            cProjectile *pProjectile = *ppFree;
            if (pProjectile)
                freeFlags[pProjectile - m_pPoolBase] = 0;
            ++ppFree;
        }

        for (unsigned int i = 0; i < 300; ++i)
        {
            if (freeFlags[i])
            {
                cProjectile *pProjectile = &m_pool[i];
                InitProjectileNode(&pProjectile->m_node);
                m_array[m_index] = pProjectile;
                unsigned int next = m_index + 1;
                --m_count;
                m_index = next;
                if (next >= m_capacity)
                    m_index = 0;
            }
        }
    }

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