// Activity::cGlobalLightPropSpawnPoint (Crackdown 2): STAND-IN. The class statics (StaticCreateClass 0x823D0FC8, MakeNew
// 0x823D1068) are from its registrars in CD2's initializer run, base Activity::cSpawnPoint from CD2's inheritance
// registrar; names from RuffKing (ActivityManager/SpawnPoint/cGlobalLightPropSpawnPoint.h), which has the two lights
// after the base, as CD2 does: cProp's TurnOffLights (0x8272B0D0) switches them off at +0x70. The virtuals are not
// modelled yet.
#ifndef ACTIVITY_CGLOBALLIGHTPROPSPAWNPOINT_H
#define ACTIVITY_CGLOBALLIGHTPROPSPAWNPOINT_H

#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "Activity/cSpawnPoint.h"
#include "VFX/cGlobalLight.h"

namespace Activity
{
    class cGlobalLightPropSpawnPoint : public cSpawnPoint
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcGlobalLightPropSpawnPointClass;
        // RuffKing's (out of line there); CD2 expands it into cProp's TurnOffLights.
        void TurnOffLights()
        {
            for (int i = 0; i < 2; ++i)
            {
                if (m_pGlobalLight[i])
                    m_pGlobalLight[i]->SetMode(0);
            }
        }

    protected:
        VFX::cGlobalLight *m_pGlobalLight[2];           // 0x70

        CD2_LAYOUT_CHECKS(cGlobalLightPropSpawnPoint,
            CD2_OFFSET(cGlobalLightPropSpawnPoint, m_pGlobalLight, 0x70))
    };
}

#endif // ACTIVITY_CGLOBALLIGHTPROPSPAWNPOINT_H
