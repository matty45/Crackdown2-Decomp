#include "rws/attributes.h"
// unknown::cPopulationZone: interface stand-in. CD2 constructor 0x8280C388
// constructs CAttributeHandler at +0 and calls cZone's constructor at +0x18;
// registered-class interface is +0x2C. Instance storage remains incomplete.
// StaticCreateClass (0x8280C090) builds cClass(0x416, "cPopulationZone", 0x150); 0x150 is the size its registrar gives.
#ifndef UNKNOWN_CPOPULATIONZONE_H
#define UNKNOWN_CPOPULATIONZONE_H

#include "fun_runtime/class.h"
#include "unknown/cZone.h"

namespace GangManager { class cGangInfo; }

namespace unknown
{
    class cPopulationZone : public RWS::CAttributeHandler, public cZone
    {
    public:
        // CD2 table 0x82155A9C has 13 primary slots. Names/signatures of these slots remain unrecovered.
        virtual void vf11(); // primary slot 11
        // Slot 12 is now identified by CD2 0x8280BFE8 and its class-name string.
        virtual const char *RetClassName() const; // primary slot 12

        // CD2 script registrations name these methods and their two stored gang pointers.
        GangManager::cGangInfo *RetGangInControl() const;
        void SetGangInControl(GangManager::cGangInfo *);
        void SetInitialGangInControl(GangManager::cGangInfo *);
        // CD2 script methods registered by RegisterMethods (0x8280C128); bodies not written yet. Their invokes read the
        // argument types (0x8280CC58 an object, 0x8280CCD8 two bytes, a number and a string); parameter names ours.
        void SetCivilianGang(GangManager::cGangInfo *pGang);                                            // 0x8280C870
        void SetupCivPedestrian(unsigned char nIndex, unsigned char nSlot, float fWeight, const char *sName); // 0x8280C898
        void SetupCivVehicle(unsigned char nIndex, unsigned char nSlot, float fWeight, const char *sName);    // 0x8280C9B0
        void ClearPopData();                                                                            // 0x8280CAE0
        // CD2 0x8280C068: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x8280BFF8: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        // CD2 0x8280C498 clears both gang pointers before cZone's and CAttributeHandler's destructors run.
        virtual ~cPopulationZone();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcPopulationZoneClass;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static Fun_Runtime::cClass &StaticCreateClass();
    private:
        unsigned char m_unmodelled50[4];
        GangManager::cGangInfo *m_pInitialGangInControl;
        GangManager::cGangInfo *m_pGangInControl;
        unsigned char m_unmodelled5C[0x150 - 0x5C];
        // CD2: cPopulationZone's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x8280C500
        virtual bool AllocatedFromFixedPool(); // 10: 0x8288FB78
    private:
        CD2_LAYOUT_CHECKS(cPopulationZone,
            CD2_SIZE(cPopulationZone, 0x150)
            CD2_OFFSET(cPopulationZone, m_pInitialGangInControl, 0x54)
            CD2_OFFSET(cPopulationZone, m_pGangInControl, 0x58))
    };
}

#endif // UNKNOWN_CPOPULATIONZONE_H
