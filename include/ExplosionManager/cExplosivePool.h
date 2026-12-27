// STAND-IN: the manager's pool of cExplosive objects. RuffKing declares it
// Fun_Runtime::cPool<ExplosionManager::cExplosive,250> at 0x83A80 (size 0xEE70);
// CD2's cExplosionManager::GetExplosive (0x8263F3E0) allocates from the copy at
// 0x83A30, where the later fields are shifted by -0x50, through the shared cPoolBase
// fields (include/fun_runtime/pool.h). The slots and objects are opaque here (cExplosive's
// header needs the manager's), and Free's name is ours; only its call shape is known.
#ifndef EXPLOSIONMANAGER_CEXPLOSIVEPOOL_H
#define EXPLOSIONMANAGER_CEXPLOSIVEPOOL_H

#include "cd2/layout.h"
#include "fun_runtime/pool.h"

namespace ExplosionManager
{
    class cExplosive;

    class cExplosivePool : public Fun_Runtime::cPoolBase<cExplosive>
    {
    public:
        cExplosivePool();
        void Free(cExplosive *pExplosive);

    private:
        unsigned char m_storage[0xEE70 - 0x20];

        CD2_LAYOUT_CHECKS(cExplosivePool, CD2_SIZE(cExplosivePool, 0xEE70))
    };
}

#endif // EXPLOSIONMANAGER_CEXPLOSIVEPOOL_H
