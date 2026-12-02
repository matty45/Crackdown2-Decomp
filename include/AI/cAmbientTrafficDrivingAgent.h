// AI::cAmbientTrafficDrivingAgent (Crackdown 2): STAND-IN for its RetAgentClassID only. RuffKing's
// cAmbientTrafficDrivingAgent : cSimpleDrivingAvoidanceAgent (AI/Agents/VehicleAgents/cAmbientTrafficDrivingAgent.h);
// CD2's table 0x82004678 extends cSimpleDrivingAvoidanceAgent's 20 slots with its own (21 is 0x82424340), its slot 14
// being 0x823ECBA8. CreateAgent<cAmbientTrafficDrivingAgent> (0x823F60C8) installs that table; the reference-named
// fields (0x54..) are not modelled yet.
#ifndef AI_CAMBIENTTRAFFICDRIVINGAGENT_H
#define AI_CAMBIENTTRAFFICDRIVINGAGENT_H

#include "AI/cSimpleDrivingAvoidanceAgent.h"

namespace AI
{
    class cAmbientTrafficDrivingAgent : public cSimpleDrivingAvoidanceAgent
    {
    public:
        // RuffKing's: the type's ID, allocated on first use (CD2 expands it into CreateAgent and RetAgentClassID).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual unsigned short RetAgentClassID();
    };
}

#endif // AI_CAMBIENTTRAFFICDRIVINGAGENT_H
