// Vehicle::cLandVehicleProfile: bases from RuffKing (cLandVehicleData, cRigidBodyProfile). The compiler places the
// polymorphic cRigidBodyProfile first; CD2's destructor (0x8269FA68) calls ~cRigidBodyProfile on the object and then
// cLandVehicleData's out-of-line destructor (0x8269DFE0) at 0x300. Size 0x8E0 (registrar), so cLandVehicleData is
// 0x5E0 bytes; its fields are not modelled.
#ifndef Vehicle_cLandVehicleProfile_H
#define Vehicle_cLandVehicleProfile_H

#include "PHYSICS/cRigidBodyProfile.h"
#include "cd2/layout.h"

namespace Vehicle
{
    // 16-byte aligned: RuffKing's cLandVehicleData holds Fun_Runtime::Vec3 members (m_HLPosOffset, m_DSSize, ...), and
    // CD2's derived profiles need it (cCarProfile: event at 0x8E0, size 0x8F0; cSixWheelerProfile: size 0x900).
    __declspec(align(16)) class cLandVehicleData
    {
    public:
        ~cLandVehicleData();

    protected:
        unsigned char m_unmodelled[0x444];
        // Names ours: cLandVehicleProfile::SetupMultiAxles (0x826A4088) clears these two bytes at
        // 0x444/0x445 (0x744/0x745 in the derived profile); cEightWheelerProfile's override
        // (0x8269C5D8) sets them to 1. RuffKing's cLandVehicleData has Vec3 members around here
        // (m_HLPosOffset, m_DSSize); which pair these are is not yet recovered.
        bool m_bMultiAxleFlagA;   // 0x444
        bool m_bMultiAxleFlagB;   // 0x445
        unsigned char m_unmodelled446[0x5E0 - 0x446];

        CD2_LAYOUT_CHECKS(cLandVehicleData,
            CD2_SIZE(cLandVehicleData, 0x5E0)
            CD2_OFFSET(cLandVehicleData, m_bMultiAxleFlagA, 0x444)
            CD2_OFFSET(cLandVehicleData, m_bMultiAxleFlagB, 0x445))
    };

    class cLandVehicleProfile : public cLandVehicleData, public PHYSICS::cRigidBodyProfile
    {
    public:
        // CD2 0x8269F780: MakeNew (0x8269F730) calls it out of line with only this.
        cLandVehicleProfile();
        virtual ~cLandVehicleProfile();
        // CD2 primary table 0x821334BC: resource handler, wheel-count Init,
        // and SetupMultiAxles at slots 1, 2 and 3. Names from RuffKing.
        virtual bool HandleResources(const RWS::CAttributePacket &);
        virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &, unsigned char);
        virtual void SetupMultiAxles();
        // CD2 0x8269FA58: attribute-handler vtable slot 6, returning Ret_OK.
        virtual Fun_Runtime::RetVal Term();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;

        // CD2: cLandVehicleProfile's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x8269FB28
    public:
        CD2_LAYOUT_CHECKS(cLandVehicleProfile, CD2_SIZE(cLandVehicleProfile, 0x8E0))
    };
}

#endif
