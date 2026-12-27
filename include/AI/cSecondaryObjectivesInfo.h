// STAND-IN: RuffKing declares this class in cMission.h. CD2 factory 0x82458CC0
// confirms the ten objectives, GUID handler at +0x40 and complete size 0x54.
#ifndef AI_CSECONDARYOBJECTIVESINFO_H
#define AI_CSECONDARYOBJECTIVESINFO_H

#include "rws/attributes.h"
#include "rws/systemcommands.h"
#include "fun_runtime/class.h"
#include "editor/guid_event_handler.h"

namespace AI
{
    // Opaque system-command iterator used by cSecondaryObjectivesInfo::HandleSystemCommands (CD2 0x824591E8).
    // Its 4-byte state holds a node pointer; the node's first word is tested. Layout beyond that is not recovered.
    struct cSystemCommandNode
    {
        unsigned int m_nCommand;
    };
    struct cSystemCommandIterator
    {
        cSystemCommandNode *m_pNode;
    };
    extern unsigned int g_8308C548;

    class cSecondaryObjectivesInfo : public RWS::CSystemCommands, public RWS::CAttributeHandler
    {
    public:
        enum eObjectiveType
        {
            eObjectiveType_None = 0, eObjectiveType_RoadRace, eObjectiveType_RooftopRace,
            eObjectiveType_TacLoc, eObjectiveType_Breach, eObjectiveType_AgilityRenegadeOrb,
            eObjectiveType_DrivingRenegadeOrb, eObjectiveType_VehicleStuntRing,
            eObjectiveType_WingsuitRing, eObjectiveType_Num
        };
        // RuffKing's attribute IDs; CD2's HandleAttributes (0x82458EC0) jumps through a ten-entry table, one store each.
        enum LoadParameterTypes
        {
            CMD_Obj1 = 0, CMD_Obj2, CMD_Obj3, CMD_Obj4, CMD_Obj5,
            CMD_Obj6, CMD_Obj7, CMD_Obj8, CMD_Obj9, CMD_Obj10
        };
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        // CD2 expands construction and destruction into their allocation wrappers.
        __forceinline cSecondaryObjectivesInfo()
        {
            for (unsigned int i = 0; i < 10; ++i)
                m_Objectives[i] = eObjectiveType_None;
        }
        virtual ~cSecondaryObjectivesInfo() {}
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        // CD2 table 0x82102CE8 has these reference-named slots 11..15.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        virtual void Destruct();
        virtual void HandleSystemCommands(const RWS::CAttributePacket &);
        // RuffKing's script methods; CD2 inlines both into cMission::RetFirstUncompletedSecondaryObjective.
        unsigned int RetNumObjectives()
        {
            unsigned int n = 0;
            for (; n < 10; ++n)
            {
                if (m_Objectives[n] == eObjectiveType_None)
                    return n;
            }
            return 10;
        }
        eObjectiveType RetObjective(unsigned int index) { return m_Objectives[index]; }
    private:
        eObjectiveType m_Objectives[10];
        Editor::cGUIDEventHandler<cSecondaryObjectivesInfo> m_EventHandler;
        CD2_LAYOUT_CHECKS(cSecondaryObjectivesInfo,
            CD2_SIZE(cSecondaryObjectivesInfo, 0x54)
            CD2_OFFSET(cSecondaryObjectivesInfo, m_Objectives, 0x18)
            CD2_OFFSET(cSecondaryObjectivesInfo, m_EventHandler, 0x40))
    };
}
#endif
