#include "rws/attributes.h"
// AI::cAgencyGarage (Crackdown 2): STAND-IN with only what its matched functions need; its bases are not modelled yet.
// Its class-factory registrar (0x82F8B1E8) registers "cAgencyGarage" with MakeNew (0x82479B80) and size 0x380.
#ifndef AI_CAGENCYGARAGE_H
#define AI_CAGENCYGARAGE_H

#include "rws/systemcommands.h"
#include "rws/eventhandler.h"
#include "rws/dynamicallocationpolicy.h"
#include "GDb/cDebugPageHandler.h"
#include "SaveGame/cLoadSaveObject.h"
#include "fun_runtime/vector.h"

namespace GOM { class cObjectPrototype; }

// Reconstruction update: method-only declaration, not an allocation layout.
// CD2 constructor 0x82479BD8 and the reference cAgencyGarage header establish
// CAttributeHandler at +0, CEventHandler +0x18, cDebugPageHandler +0x1C and
// cLoadSaveObject +0x20. Table 0x82104630 is its registered-class/debug interface.
// Initializer 0x82F8B130 creates descriptor (0x9F3A3, "cAgencyGarage", 0x380)
// and stores its pointer at 0x8381CE2C.

namespace AI
{
    class cAgencyGarage : public RWS::CSystemCommands, public RWS::CAttributeHandler,
        public RWS::CEventHandler, public RWS::DynamicAllocationPolicy,
        public GDb::cDebugPageHandler, public SaveGame::cLoadSaveObject
    {
    public:
        static const Fun_Runtime::cClass *ms_pcAgencyGarageClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        virtual void Destruct();
        virtual void HandleSystemCommands(const RWS::CAttributePacket &);
        virtual void HandleEvents(RWS::CMsg &);
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual ~cAgencyGarage();
        // CD2 0x82479BD8: out of line, called by MakeNew (0x82479B80).
        cAgencyGarage();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);

        // CD2 layout, from constructor 0x82479BD8 (vector allocator slots are the words before each cVector's
        // begin/end/capacity) and the three level lookups at 0x8247AAB8/0x8247AB10/0x8247AB68.
        char RetLevelVehicleUnlockedAt(unsigned int nPrototypeGUID);
        char RetLevelFirearmUnlockedAt(unsigned int nPrototypeGUID);
        char RetLevelExplosiveUnlockedAt(unsigned int nPrototypeGUID);
        // RuffKing's override; CD2 0x8247AD68, slot 0 of the cLoadSaveObject table 0x8210463C the constructor installs.
        virtual void Load(SaveGame::cLoadStream *pStream);
        virtual void Save(SaveGame::cSaveStream *pStream);

    private:
        typedef Fun_Runtime::cVector<GOM::cObjectPrototype *> cPrototypeVector;
        // CD2 keeps both save helpers out of line (Save at 0x8247ABC0); our stand-in body is smaller than CD2's
        // because WriteUInt16 is out of line here, so keep LTCG from expanding it into Save.
        static __declspec(noinline) void SavePrototypes(SaveGame::cSaveStream *pStream,
            const cPrototypeVector &aPrototypes);
        unsigned char m_unmodelled25[0x28 - 0x25];
        cPrototypeVector m_vStoredVehicles;         // 0x28
        cPrototypeVector m_vStoredFirearms;         // 0x38
        cPrototypeVector m_vStoredExplosives;       // 0x48
        cPrototypeVector m_vLevelVehicles[6];       // 0x58
        cPrototypeVector m_vLevelFirearms[6];       // 0xB8
        cPrototypeVector m_vLevelExplosives[6];     // 0x118
        unsigned char m_unmodelled178[0x380 - 0x178];

        CD2_LAYOUT_CHECKS(cAgencyGarage, CD2_SIZE(cAgencyGarage, 0x380)
            CD2_OFFSET(cAgencyGarage, m_vStoredVehicles, 0x28)
            CD2_OFFSET(cAgencyGarage, m_vStoredFirearms, 0x38)
            CD2_OFFSET(cAgencyGarage, m_vStoredExplosives, 0x48)
            CD2_OFFSET(cAgencyGarage, m_vLevelVehicles, 0x58)
            CD2_OFFSET(cAgencyGarage, m_vLevelFirearms, 0xB8)
            CD2_OFFSET(cAgencyGarage, m_vLevelExplosives, 0x118))

    };
}

#endif // AI_CAGENCYGARAGE_H


