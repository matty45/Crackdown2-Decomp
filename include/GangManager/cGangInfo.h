// GangManager::cGangInfo: one gang's population data. CD2's constructor (0x826779A8) installs cScriptHost's primary and
// registered-class tables at +0/+0x14, stores the ID after that base and clears the four population blocks; its class
// descriptor (factory 0x82677910, initializer 0x82FDD270) gives the name and the size, 0x1764. Member names and order
// are Burn's; the offsets are CD2's constructor's, 0x18 after Burn's (cScriptHost for Burn's bare vptr). The prototype
// pointer and the two limit tables are not touched by the constructor: they are placed by Burn's order, which fills the
// gaps exactly.
#ifndef GANGMANAGER_CGANGINFO_H
#define GANGMANAGER_CGANGINFO_H
#include "fun_runtime/scripthost.h"
#include "GangManager/tCivilianGangData.h"
#include "GangManager/tEnforcerGangData.h"
#include "cd2/layout.h"
#include <string.h>
namespace GangManager
{
    class cFactionInfo;
    class cGangInfoPrototype;

    class cGangInfo : public Fun_Runtime::cScriptHost
    {
    public:
        cGangInfo(unsigned int nID);
        // CD2's 104-byte deleting wrapper restores both tables before cScriptHost cleanup.
        virtual ~cGangInfo() {}
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcGangInfoClass;

        // Burn's three functions; CD2 expands them in the constructor.
        void ClearPopData()
        {
            ClearCivilianData(m_CivilianData);
            ClearEnforcerData(m_EnforcerData);
            ClearCivilianData(m_CivilianDataNighttime);
            ClearEnforcerData(m_EnforcerDataNighttime);
        }
        void ClearCivilianData(tCivilianGangData &civData) { memset(&civData, 0, sizeof(civData)); }
        void ClearEnforcerData(tEnforcerGangData &enfData) { memset(&enfData, 0, sizeof(enfData)); }

    private:
        unsigned int m_nID;
        tCivilianGangData m_CivilianData;
        tEnforcerGangData m_EnforcerData;
        tCivilianGangData m_CivilianDataNighttime;
        tEnforcerGangData m_EnforcerDataNighttime;
        bool m_bUseEnforcerLevelZero;
        bool m_bDaytime;
        bool m_bUseNightData;
        bool m_bUseNightTrafficScalars;
        cGangInfoPrototype *m_pPrototype;
        cFactionInfo *m_pParentFaction;
        float m_fBeaconNightTrafficScalars[3];
        unsigned int m_nARVehicleLimits[5];
        unsigned int m_nARPedLimits[5];
        unsigned int m_nCurrentNightScalar;

    public:
        CD2_LAYOUT_CHECKS(cGangInfo,
            CD2_SIZE(cGangInfo, 0x1764)
            CD2_OFFSET(cGangInfo, m_nID, 0x1C)
            CD2_OFFSET(cGangInfo, m_CivilianData, 0x20)
            CD2_OFFSET(cGangInfo, m_EnforcerData, 0x120)
            CD2_OFFSET(cGangInfo, m_CivilianDataNighttime, 0xBA0)
            CD2_OFFSET(cGangInfo, m_EnforcerDataNighttime, 0xCA0)
            CD2_OFFSET(cGangInfo, m_bUseEnforcerLevelZero, 0x1720)
            CD2_OFFSET(cGangInfo, m_bDaytime, 0x1721)
            CD2_OFFSET(cGangInfo, m_bUseNightData, 0x1722)
            CD2_OFFSET(cGangInfo, m_bUseNightTrafficScalars, 0x1723)
            CD2_OFFSET(cGangInfo, m_pParentFaction, 0x1728)
            CD2_OFFSET(cGangInfo, m_fBeaconNightTrafficScalars, 0x172C)
            CD2_OFFSET(cGangInfo, m_nCurrentNightScalar, 0x1760))
    };
}
#endif
