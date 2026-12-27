// Stand-in; descriptive names are ours. cZoneManager's constructor allocates this 0x36A0-byte object, which contains
// 32 cPopulationZone instances. Its table at 0x82155B1C begins with cDebugPageHandler's RetClass/IsA entries, followed by
// the deleting destructor at 0x8280CE08. cZoneManager::RetNamedPopulationZone (0x8280BBA0) walks the zones from +0xC90
// in 0x150-byte steps up to the count byte at +0x3690; the storage before them is not recovered.
#ifndef UNKNOWN_CPOPULATIONZONEPOOL_H
#define UNKNOWN_CPOPULATIONZONEPOOL_H
#include "GDb/cDebugPageHandler.h"
#include "unknown/cPopulationZone.h"
namespace unknown
{
    class cPopulationZonePool : public GDb::cDebugPageHandler
    {
    public:
        virtual ~cPopulationZonePool();
    private:
        unsigned char m_unmodelled04[0xC90 - 4];
    public:
        cPopulationZone m_aZones[32];
        unsigned char m_nNumZones;
    private:
        unsigned char m_unmodelled3691[0x36A0 - 0x3691];
        CD2_LAYOUT_CHECKS(cPopulationZonePool,
            CD2_SIZE(cPopulationZonePool, 0x36A0)
            CD2_OFFSET(cPopulationZonePool, m_aZones, 0xC90)
            CD2_OFFSET(cPopulationZonePool, m_nNumZones, 0x3690))
    };
}
#endif
