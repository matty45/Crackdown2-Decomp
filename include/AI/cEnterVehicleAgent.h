// AI::cEnterVehicleAgent (Crackdown 2): STAND-IN, modelled from CD2's CreateAgent<cEnterVehicleAgent> (0x823F9598).
// It allocates 0x28 bytes and stores cAgent's brain at +4 and heuristic table at +8, then a byte at 0x10, the
// cSafeDeletablePointer<PHYSICS::cBody> table 0x82155680 at 0x14 and zeros at 0x20/0x24. Its RetAgentName (slot 1,
// table 0x820FE5D8, 0x82423700) returns "EnterVehicleAgent". The class name follows cExitVehicleAgent's.
// cCharacterEntityIF::EnterVehicle (0x823F3BE0) creates one, points it at the vehicle with the seat (0x82423C30) and
// activates it. Like cCoverAgent, the table's other slots live in other objects, so the class emits no vftable here.
#ifndef AI_CENTERVEHICLEAGENT_H
#define AI_CENTERVEHICLEAGENT_H

#include "AI/cAgent.h"
#include "Vehicle/cVehicle.h"
#include "PHYSICS/cBody.h"
#include "fun_runtime/safedeletablepointer.h"

namespace AI
{
    class __declspec(novtable) cEnterVehicleAgent : public cAgent
    {
    public:
        cEnterVehicleAgent(cCharacterBrain *pBrain)
            : cAgent(pBrain), m_bEntering(false), m_nSeatID(0)
        {
        }
        // RuffKing's agent pattern: the type's ID, allocated on first use (CD2 expands it into CreateAgent).
        static unsigned short StaticAgentClassID()
        {
            static unsigned short s_nAgentClassID = AllocAgentClassID();
            return s_nAgentClassID;
        }
        virtual const char *RetAgentName();
        // CD2 0x82423C30 links the vehicle's safe-pointer list into m_pVehicle and stores the seat; it returns the agent.
        void SetTargetVehicle(Vehicle::cVehicle *pVehicle, int nSeatID);
        virtual unsigned short RetAgentClassID();

    private:
        bool m_bEntering;                                            // 0x10
        Fun_Runtime::cSafeDeletablePointer<PHYSICS::cBody> m_pVehicle; // 0x14
        int m_nSeatID;                                               // 0x24

        CD2_LAYOUT_CHECKS(cEnterVehicleAgent,
            CD2_SIZE(cEnterVehicleAgent, 0x28)
            CD2_OFFSET(cEnterVehicleAgent, m_bEntering, 0x10)
            CD2_OFFSET(cEnterVehicleAgent, m_pVehicle, 0x14)
            CD2_OFFSET(cEnterVehicleAgent, m_nSeatID, 0x24))
    };
}

#endif // AI_CENTERVEHICLEAGENT_H
