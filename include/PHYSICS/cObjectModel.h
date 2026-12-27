// PHYSICS::cObjectModel (Crackdown 2): RuffKing's names and layout (Physics/collisiontypes.h, 0x120 bytes). CD2 confirms the
// material at +0xA0 (cDamageMorphManager::CalcHitMaterial, 0x825FC378) and the damage boxes at +0xB4 and the frame
// reference at +0x114 (cMorphSection::IsValidHitLocation, 0x825FC970), which leave exactly RuffKing's 24 boxes.
#ifndef PHYSICS_COBJECTMODEL_H
#define PHYSICS_COBJECTMODEL_H

#include "cd2/layout.h"
#include "Havok/hkMassProperties.h"
#include "PHYSICS/cCustomMaterial.h"

class hkShape;

namespace PHYSICS
{
    struct tDamageBox;

    class cObjectModel
    {
    public:
        static const int MAX_DAMAGE_BOXES = 24;

        const cCustomMaterial &RetMaterialData() const { return MaterialData; }
        tDamageBox *RetDamageBox(int index) const { return apDamageBox[index]; }
        unsigned char RetFrameReference() const { return nFrameReference; }

        char szName[64];                            // 0x0
    protected:
        unsigned int nHashName;                     // 0x40
        hkMassProperties MassProperties;            // 0x50
        cCustomMaterial MaterialData;               // 0xA0
        unsigned int nNumDamageBoxes;               // 0xAC
        hkShape *pShape;                            // 0xB0
        tDamageBox *apDamageBox[MAX_DAMAGE_BOXES];  // 0xB4
        unsigned char nFrameReference;              // 0x114
        unsigned char m_nPartEnumIndex;             // 0x115
        unsigned char nPad1;                        // 0x116
        unsigned char nPad2;                        // 0x117

    public:
        CD2_LAYOUT_CHECKS(cObjectModel,
            CD2_SIZE(cObjectModel, 0x120)
            CD2_OFFSET(cObjectModel, MaterialData, 0xA0)
            CD2_OFFSET(cObjectModel, apDamageBox, 0xB4)
            CD2_OFFSET(cObjectModel, nFrameReference, 0x114))
    };
}

#endif
