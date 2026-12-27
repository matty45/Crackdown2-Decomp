#ifndef unknown_cKeysToTheCityGameModePrototype_H
#define unknown_cKeysToTheCityGameModePrototype_H

#include "rws/attributes.h"
#include "GameManagement/cCampaignGameModePrototype.h"

namespace unknown
{
    class cKeysToTheCityGameModePrototype : public GameManagement::cCampaignGameModePrototype
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        virtual void HandleAttributes(const RWS::CAttributePacket &);
    };
}

#endif
