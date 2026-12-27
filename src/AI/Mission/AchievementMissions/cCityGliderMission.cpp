// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/cCityGliderMission.h"
#include "AI/cCityGliderWaypoint.h"
#include "rws/classfactory.h"

namespace AI
{
    const char pcCityGliderWaypointClassID[] = "cCityGliderWaypoint";
    const char pcCityGliderMissionClassID[] = "cCityGliderMission";

    void cCityGliderWaypoint::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        HandleSystemCommands(attr);
        for (RWS::CAttributeCommandIterator it(attr, pcCityGliderWaypointClassID); !it.IsFinished(); ++it)
        {
            if (it->GetCommandId() == CMD_Radius)
            {
                m_fRadius = it->GetAs_Real();
                m_fRadiusSq = m_fRadius * m_fRadius;
            }
        }
        if (attr.IsInstanceCreationPacket())
            m_EventHandler.Register(this, attr.GetInstanceId());
    }

    // CD2 expands it in HandleAttributes, its one caller.
    inline void cCityGliderWaypoint::HandleSystemCommands(const RWS::CAttributePacket &attr)
    {
        for (RWS::CAttributeCommandIterator it(attr, RWS::CSystemCommands::pCSystemCommandsClassID); !it.IsFinished(); ++it)
        {
            if (it->GetCommandId() == RWS::CSystemCommands::CMD_LoadMatrix)
            {
                m_mMat = it->GetAs_Mtx();
                break;
            }
        }
    }

    const Fun_Runtime::cClass *cCityGliderWaypoint::ms_pcCityGliderWaypointClass = &cCityGliderWaypoint::StaticCreateClass();

    const Fun_Runtime::cClass &cCityGliderWaypoint::RetClass() const
    {
        return *ms_pcCityGliderWaypointClass;
    }

    bool cCityGliderWaypoint::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCityGliderWaypointClass->IsA(c);
    }

    RWS::CAttributeHandler *cCityGliderWaypoint::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cCityGliderWaypoint;
    }

    const char *cCityGliderWaypoint::RetClassName() const
    {
        return "cCityGliderWaypoint";
    }

    static RWS::CClassFactory::CRegistrar cCityGliderWaypointRegistrar(
        "cCityGliderWaypoint", cCityGliderWaypoint::MakeNew, 0x90, false);

    const Fun_Runtime::cClass *cCityGliderMission::ms_pcCityGliderMissionClass = &cCityGliderMission::StaticCreateClass();

    cCityGliderMission *g_pCityGliderMission;

    const Fun_Runtime::cClass &cCityGliderMission::RetClass() const
    {
        return *ms_pcCityGliderMissionClass;
    }

    const char *cCityGliderMission::RetClassName() const
    {
        return "cCityGliderMission";
    }

    bool cCityGliderMission::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcCityGliderMissionClass->IsA(c);
    }

    RWS::CAttributeHandler *cCityGliderMission::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cCityGliderMission;
    }

    void cCityGliderMission::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        cMission::HandleAttributes(attr);
        for (RWS::CAttributeCommandIterator it(attr, pcCityGliderMissionClassID); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_Island1Waypoints:
            {
                const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                unsigned int nNum = pList->Num();
                for (unsigned int i = 0; i < nNum; i++)
                {
                    RWS::RWSGUID guid = pList->GetGUID(i);
                    cCityGliderWaypoint *pWaypoint = Editor::cGUIDLinker<cCityGliderWaypoint>::LinkToObject(guid);
                    if (pWaypoint)
                        m_IslandWaypoints[0].push_back(pWaypoint);
                }
                break;
            }
            case CMD_Island2Waypoints:
            {
                const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                unsigned int nNum = pList->Num();
                for (unsigned int i = 0; i < nNum; i++)
                {
                    RWS::RWSGUID guid = pList->GetGUID(i);
                    cCityGliderWaypoint *pWaypoint = Editor::cGUIDLinker<cCityGliderWaypoint>::LinkToObject(guid);
                    if (pWaypoint)
                        m_IslandWaypoints[1].push_back(pWaypoint);
                }
                break;
            }
            case CMD_Island3Waypoints:
            {
                const RWS::RWSGUIDList *pList = it->GetAs_RWSGUIDList();
                unsigned int nNum = pList->Num();
                for (unsigned int i = 0; i < nNum; i++)
                {
                    RWS::RWSGUID guid = pList->GetGUID(i);
                    cCityGliderWaypoint *pWaypoint = Editor::cGUIDLinker<cCityGliderWaypoint>::LinkToObject(guid);
                    if (pWaypoint)
                        m_IslandWaypoints[2].push_back(pWaypoint);
                }
                break;
            }
            }
        }
    }
}

static RWS::CClassFactory::CRegistrar cCityGliderMissionRegistrar(
    "cCityGliderMission", AI::cCityGliderMission::MakeNew, 0x440, false);
