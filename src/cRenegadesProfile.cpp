// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "rws/CResourceManager.h"
#include "rw/rwmem.h"
#include "GameManagement/cGameModeManager.h"
#include "unknown/cRenegadesGameMode.h"
#include "unknown/cRenegadesProfile.h"
#include "cd2/memory.h"

namespace unknown
{
    // CD2 0x8287ADF0: the constructor is expanded in it.
    RWS::CAttributeHandler *cRenegadesProfile::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cRenegadesProfile;
    }

    const char *cRenegadesProfile::RetClassName() const
    {
        return "cRenegadesProfile";
    }

    static RWS::CClassFactory::CRegistrar cRenegadesProfileRegistrar(
        "cRenegadesProfile", cRenegadesProfile::MakeNew, 0x40, false);

    inline cRenegadesProfile::cRenegadesProfile()
        : m_pArena(0), m_pPatrolRoute(0), m_fTravelTime(60.0f), m_fDefaultSpeed(2.0f), m_b38(true), m_b39(true),
          m_fRadius(2.0f)
    {
        for (int i = 0; i < NUM_TEAMS; i++)
        {
            m_nStartNode[i] = -1;
            m_nEndNode[i] = -1;
        }
        cRenegadesGameMode::RegisterProfile(this);
    }

    // CD2 0x8287AF20.
    cRenegadesProfile::~cRenegadesProfile()
    {
        cRenegadesGameMode::UnregisterProfile(this);
    }

    // CD2 0x8287AFB8.
    void cRenegadesProfile::HandleAttributes(const RWS::CAttributePacket &packet)
    {
        CAttributeHandler::HandleAttributes(packet);
        for (RWS::CAttributeCommandIterator it(packet, "cRenegadesProfile"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case 0:
                {
                    const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                    for (unsigned int i = 0; i < pList->Num(); i++)
                        m_pArena = GameManagement::cGameModeManager::FindArena(pList->GetGUID(i).m_Data[3]);
                }
                break;
            case 1:
                {
                    RWS::RWSGUID guid = it->GetAs_RWSGUID();
                    const char *pType = 0;
                    const char *pName = 0;
                    const void *pData = RWS::CResourceManager::FindById(&guid, &pType, 0, &pName);
                    if (pData)
                        m_pPatrolRoute = static_cast<const AI::cPatrolRoute *>(pData);
                }
                break;
            case 2:
                m_nStartNode[0] = rwSwap32(it->GetAs_UInt32());
                break;
            case 3:
                m_nStartNode[1] = rwSwap32(it->GetAs_UInt32());
                break;
            case 4:
                m_nEndNode[0] = rwSwap32(it->GetAs_UInt32());
                break;
            case 5:
                m_nEndNode[1] = rwSwap32(it->GetAs_UInt32());
                break;
            case 6:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fTravelTime = mem; }
                break;
            case 7:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fDefaultSpeed = mem; }
                break;
            case 8:
                m_b38 = rwSwap32(it->GetAs_UInt32()) != 0;
                break;
            case 9:
                m_b39 = rwSwap32(it->GetAs_UInt32()) != 0;
                break;
            case 10:
                { float mem = it->GetAs_float(); RwMemNative32(&mem, 4); m_fRadius = mem; }
                break;
            }
        }
        packet.IsInstanceCreationPacket();
    }
}
