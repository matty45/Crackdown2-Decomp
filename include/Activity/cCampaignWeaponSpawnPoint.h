// Activity::cCampaignWeaponSpawnPoint (Crackdown 2): STAND-IN for the class statics only (StaticCreateClass 0x823D0270, MakeNew 0x823D0310, from its registrars in CD2's
// initializer run); RuffKing names the class in cCampaignWeaponSpawnPoint.obj. No layout or virtuals are modelled yet;
// base Activity::cSpawnPointBase from CD2's inheritance registrar.
#ifndef ACTIVITY_CCAMPAIGNWEAPONSPAWNPOINT_H
#define ACTIVITY_CCAMPAIGNWEAPONSPAWNPOINT_H

#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "Activity/cSpawnPointBase.h"

namespace Activity
{
    class cCampaignWeaponSpawnPoint : public cSpawnPointBase
    {
    public:
        // CD2 0x823D0200 / 0x823D0210: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcCampaignWeaponSpawnPointClass;
        // RuffKing's name; CD2 0x823D0AF0 (in the order-list region) unlinks the spawn point's state list and
        // records a new spawn timestamp. cEquipment's campaign-pickup clear (0x82605F70) calls it.
        void FlagForRespawn();
    };
}

#endif // ACTIVITY_CCAMPAIGNWEAPONSPAWNPOINT_H
