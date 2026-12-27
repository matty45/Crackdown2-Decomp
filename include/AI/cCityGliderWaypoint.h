#ifndef AI_CCITYGLIDERWAYPOINT_H
#define AI_CCITYGLIDERWAYPOINT_H

#include "cd2/layout.h"
#include "cd2/memory.h"
#include "editor/guid_event_handler.h"
#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "rws/attributes.h"
#include "rws/dynamicallocationpolicy.h"
#include "rws/eventhandler.h"
#include "rws/systemcommands.h"

// Bases, members and names from RuffKing (defined there next to cCityGliderMission). CD2's MakeNew (0x82489610) allocates
// 0x90 bytes, installs the tables 0x821054E4 and 0x82105520 (event interface at +0x18), clears the squared radius and
// builds the matrix at +0x30 and the GUID handler at +0x70. The primary table holds RetClass/IsA/RetClassName in slots
// 11-13.
namespace AI
{
    class cCityGliderWaypoint : public RWS::CSystemCommands, public RWS::CAttributeHandler,
        public RWS::DynamicAllocationPolicy, public RWS::CEventHandler
    {
    public:
        static __forceinline Fun_Runtime::cClass &StaticCreateClass()
        {
            // CD2 inlines the local-static guard and descriptor creation into the global initializer (0x82F8E1D8);
            // /Ob1 declines a plain inline function here, and CD2 keeps no separate copy.
            static Fun_Runtime::cClass *cCityGliderWaypointClass = new Fun_Runtime::cClass(0x9F025, "cCityGliderWaypoint", 0x90);
            return *cCityGliderWaypointClass;
        }
        static const Fun_Runtime::cClass *ms_pcCityGliderWaypointClass; // CD2 0x8381D8F0
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &packet, bool);

        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        virtual void Destruct();

        enum LoadParameterTypes
        {
            CMD_Radius = 0,
        };
        // RuffKing's constructor; CD2 expands it in MakeNew, its one caller.
        cCityGliderWaypoint() : m_fRadiusSq(0.0f) {}
        virtual void HandleAttributes(const RWS::CAttributePacket &attr); // 1: 0x8239CFA8
        void HandleSystemCommands(const RWS::CAttributePacket &attr);
        virtual void HandleEvents(RWS::CMsg &pMsg);

    private:
        float m_fRadiusSq;                                             // 0x20
        float m_fRadius;                                               // 0x24
        Fun_Runtime::Mtx m_mMat;                                       // 0x30
        Editor::cGUIDEventHandler<cCityGliderWaypoint> m_EventHandler; // 0x70

        CD2_LAYOUT_CHECKS(cCityGliderWaypoint,
            CD2_SIZE(cCityGliderWaypoint, 0x90)
            CD2_OFFSET(cCityGliderWaypoint, m_fRadiusSq, 0x20)
            CD2_OFFSET(cCityGliderWaypoint, m_fRadius, 0x24)
            CD2_OFFSET(cCityGliderWaypoint, m_mMat, 0x30)
            CD2_OFFSET(cCityGliderWaypoint, m_EventHandler, 0x70))
    };
}

#endif
