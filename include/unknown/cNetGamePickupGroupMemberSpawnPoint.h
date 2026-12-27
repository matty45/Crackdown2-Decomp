#ifndef unknown_cNetGamePickupGroupMemberSpawnPoint_H
#define unknown_cNetGamePickupGroupMemberSpawnPoint_H

#include "rws/attributes.h"
#include "GameManagement/cNetGamePickupSpawnPoint.h"

namespace unknown
{
    class cNetGamePickupGroupMemberSpawnPoint : public GameManagement::cNetGamePickupSpawnPoint
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual void DestroyPickup();
    };
}

#endif
