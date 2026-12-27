// src/AI/Agents/cFollowAgent.cpp
//
// Partial cFollowAgent object (the class is not in the reference builds; include/AI/cFollowAgent.h has the evidence).
// Only what CreateAgent<cFollowAgent> (0x823F6E48, in cCharacterEntityIF.cpp) needs is here: the constructor, which CD2
// expands there (config/expanded_functions.txt), and the first functions of the agent's table. Think (0x8240DC90) and
// its helpers follow them and are open.

#include "fun_runtime/class.h"
#include "AI/cFollowAgent.h"
#include "AI/cCharacterBrain.h"
#include "AI/cCharacterEntityIF.h"

namespace AI
{
    cFollowAgent::cFollowAgent(cCharacterBrain *pBrain)
        : cMoveAgent(pBrain), m_fMinDistance(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
          m_fMaxDistance(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0), m_fWalkDistance(1.5f), m_fRunDistance(2.0f),
          m_bPositionFound(false)
    {
    }

    void cFollowAgent::OnEnter()
    {
        m_pBrain->RetCharacterEntityIF()->SetMovementType(1);
        m_bPositionFound = true;
    }
}
