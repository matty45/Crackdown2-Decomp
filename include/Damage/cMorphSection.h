// Damage::cMorphSection (Crackdown 2): STAND-IN. Name, member names and size (16 bytes) from RuffKing
// (Damage/cDamageMorphManager.h). CD2's cDamageMorphManager::CalcHitMaterial (0x825FC378) reads the component at +8
// and the damage byte at +0xD and calls IsValidHitLocation (0x825FC970), as RuffKing's does. The name and hash are not
// used by any matched code yet.
#ifndef DAMAGE_CMORPHSECTION_H
#define DAMAGE_CMORPHSECTION_H

#include "cd2/layout.h"

namespace Fun_Runtime { class Vec3; class Mtx; }

namespace Damage
{
    class cComponent;

    class cMorphSection
    {
    public:
        bool IsValidHitLocation(const Fun_Runtime::Vec3 &vecHitLocation, const Fun_Runtime::Mtx &matXForm,
            float *pRetDist);

        char *m_sName;                                  // 0x0
        unsigned int m_nHashName;                       // 0x4
        cComponent *m_pComponent;                       // 0x8
        unsigned char m_nIndex;                         // 0xC
        unsigned char m_nDamage;                        // 0xD
        bool m_bDirty;                                  // 0xE

        CD2_LAYOUT_CHECKS(cMorphSection,
            CD2_SIZE(cMorphSection, 0x10)
            CD2_OFFSET(cMorphSection, m_pComponent, 8)
            CD2_OFFSET(cMorphSection, m_nDamage, 0xD))
    };
}

#endif // DAMAGE_CMORPHSECTION_H
