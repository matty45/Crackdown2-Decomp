// STAND-IN: RuffKing cStaticBody derives from cBody. CD2 StaticCreateClass
// at 0x8268AE08 gives size 0x260; the final 0x10 bytes remain unmodelled.
#ifndef PHYSICS_CSTATICBODY_H
#define PHYSICS_CSTATICBODY_H
#include "PHYSICS/cBody.h"
namespace PHYSICS
{
    class cColData;
    class cStaticBody : public cBody
    {
    public:
        // CD2 MakeNew allocates 0x260 and invokes this no-argument constructor at 0x8268AEA0.
        cStaticBody();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2 initializer 0x82FE02D8 stores StaticCreateClass() here; 0x826369B0 tests it. Name is the reference member.
        static const Fun_Runtime::cClass *ms_pcStaticBodyClass;
    protected:
        // RuffKing name/type (0x290 there; Burn 0x200): CD2 0x8268AF20 clears it, 0x82808D38 stores GetResource().
        PHYSICS::cColData *m_pCollisionData; // 0x250
        unsigned char m_unmodelled254[0x260 - 0x254];
        CD2_LAYOUT_CHECKS(cStaticBody,
            CD2_SIZE(cStaticBody, 0x260)
            CD2_OFFSET(cStaticBody, m_pCollisionData, 0x250))
    };
}
#endif

