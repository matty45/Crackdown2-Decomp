// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "AI/cBreachHole.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"

namespace AI
{
    const Fun_Runtime::cClass *cBreachHole::ms_pcBreachHoleClass = &cBreachHole::StaticCreateClass();

    cBreachHole::cBreachHole() {}

    const Fun_Runtime::cClass &cBreachHole::RetClass() const
    {
        return *ms_pcBreachHoleClass;
    }

    const char *cBreachHole::RetClassName() const
    {
        return "cBreachHole";
    }

    bool cBreachHole::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcBreachHoleClass->IsA(c);
    }

    RWS::CAttributeHandler *cBreachHole::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cBreachHole();
    }
}

static RWS::CClassFactory::CRegistrar cBreachHoleRegistrar(
    "cBreachHole", AI::cBreachHole::MakeNew, 0x1C0, false);

namespace AI
{
    Fun_Runtime::cClass &cBreachHole::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cBreachHoleClass = new Fun_Runtime::cClass(0x9F01F, "cBreachHole", 0x1C0);
        return *cBreachHoleClass;
    }

    void cBreachHole::HandleSystemCommands(const RWS::CAttributePacket &packet)
    {
        for (RWS::CAttributeCommandIterator it(packet, RWS::CSystemCommands::pCSystemCommandsClassID);
             !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case RWS::CSystemCommands::CMD_LoadMatrix:
                m_mMat = it->GetAs_Mtx();
                return;
            }
        }
    }

    void cBreachHole::StartDeActivateBreachHole()
    {
        if (m_eBreachHoleState != eBHS_Closed)
        {
            if (m_fCurrentTimer > m_fOpenTimer)
                m_fCurrentTimer = m_fOpenTimer;
            ChangeState(eBHS_Closing);
        }
        if (m_pAlternateBreach)
            m_pAlternateBreach->StartDeActivateBreachHole();
    }

    void cBreachHole::ChangeState(eBreachHoleState eBHSNewState)
    {
        if (m_eBreachHoleState != eBHSNewState)
        {
            ExitState(m_eBreachHoleState);
            m_eBreachHoleState = eBHSNewState;
            EnterState(eBHSNewState);
        }
    }
}
