// STAND-IN: the manager's pool of cExplosive objects. RuffKing declares it
// Fun_Runtime::cPool<ExplosionManager::cExplosive,250> at 0x83A80 (size 0xEE70);
// CD2's cExplosionManager::GetExplosive (0x8263F3E0) allocates from the copy at
// 0x83A30, where the later fields are shifted by -0x50. The storage is opaque
// here and the member/function names are ours; only Free's call shape is known.
#ifndef EXPLOSIONMANAGER_CEXPLOSIVEPOOL_H
#define EXPLOSIONMANAGER_CEXPLOSIVEPOOL_H

#include "cd2/layout.h"

namespace ExplosionManager
{
    class cExplosive;

    class cExplosivePool
    {
    public:
        void Free(cExplosive *pExplosive);

    private:
        unsigned char m_storage[0xEE70];

        CD2_LAYOUT_CHECKS(cExplosivePool, CD2_SIZE(cExplosivePool, 0xEE70))
    };
}

#endif // EXPLOSIONMANAGER_CEXPLOSIVEPOOL_H
