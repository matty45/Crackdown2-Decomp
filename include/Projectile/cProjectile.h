// STAND-IN: the names and the modelled extent are ours. CD2 0x8262E550 allocates a 300-entry pool whose entries are
// 0x200 bytes; 0x8262F778 initialises the 0x10-byte subobject at entry+0x10, then stores the entry in the pool's
// array. Only the fields those two functions touch are modelled.
#ifndef PROJECTILE_CPROJECTILE_H
#define PROJECTILE_CPROJECTILE_H

#include "cd2/layout.h"

namespace Projectile
{
    struct cProjectileNode
    {
        unsigned char m_unmodelled[0x10];
    };

    // Name ours: CD2 0x821D19B0, called on the entry's +0x10 subobject by the pool insert.
    extern void InitProjectileNode(cProjectileNode *pNode);

    class cProjectile
    {
    public:
        void *m_unmodelled00;        // 0x0
        void *m_unmodelled04;        // 0x4
        void *m_unmodelled08;        // 0x8
        void *m_unmodelled0C;        // 0xC
        cProjectileNode m_node;      // 0x10
    private:
        // CD2 0x8262E550 allocates a 300-entry pool whose entries advance by 0x200 bytes (0x8262F858).
        unsigned char m_unmodelled20[0x200 - 0x20];

        CD2_LAYOUT_CHECKS(cProjectile,
            CD2_SIZE(cProjectile, 0x200)
            CD2_OFFSET(cProjectile, m_node, 0x10))
    };

    class cProjectilePool
    {
    public:
        void *m_unmodelled00;        // 0x0
        unsigned int m_capacity;     // 0x4 (300, ctor 0x8262E550)
        unsigned int m_count;        // 0x8
        unsigned int m_unmodelled0C; // 0xC
        unsigned int m_index;        // 0x10
        cProjectile **m_array;       // 0x14 (300 entries, ctor 0x8262E550)
        cProjectile *m_pPoolBase;    // 0x18 (embedded pool base, 0x8262F858
                                     //      subtracts it from a free-list pointer)
        unsigned int m_unmodelled1C; // 0x1C (0x8262F858's free table starts at 0x20)
        cProjectile *m_freeArray[300]; // 0x20 (0x8262F858's 300-pointer free table)
        cProjectile m_pool[300];     // 0x4D0

        // Name ours: frees every projectile back into the ring (CD2 0x8262F858).
        void Reset();

        // Name ours: inserts pProjectile at m_index and advances the ring index.
        void AddProjectile(cProjectile *pProjectile);
    };
}

#endif // PROJECTILE_CPROJECTILE_H
