// src/Damage/cDamageMorphManager.cpp
//
// Damage::cDamageMorphManager (RuffKing's Damage/cDamageMorphManager.cpp). CD2's object runs at least from the deleting
// destructor (0x825FC0E0) to ForceDamagedFraction (0x825FC7F8), both in the class's table 0x8211EB08; config/splits.txt
// has the range. Its other functions are open (py -I tools/cd2.py tasks src/Damage/cDamageMorphManager.cpp).
//
// cVehicle's destructor (0x826CE0E8) keeps a value in r5 across ClearMorphSections, which never writes r5: under LTCG
// it needs this body.

#include "Damage/cDamageMorphManager.h"
#include "Damage/cMorphSection.h"

namespace Damage
{
    // CD2 0x825FC728: return every section to the pool.
    void cDamageMorphManager::ClearMorphSections()
    {
        cMorphSection **end = &m_apMorphSections[m_nNumMorphSections];
        for (cMorphSection **it = m_apMorphSections; it != end; ++it)
            ms_MorphSectionPool.ReturnOne(*it);
        m_nNumMorphSections = 0;
    }
}
