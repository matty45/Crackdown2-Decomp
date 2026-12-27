// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "CHARACTER/characterconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "fun_runtime/script_type_registrar.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/inheritance_registrar.h"
#include "fun_runtime/scripthost.h"
#include "rws/classfactory.h"
#include "Sim/cTimeOfDay.h"
#include "Sim/cTODNotification.h"
#include "AI/cTimePeriodChangedEvent.h"
#include "AI/cTODDawnEvent.h"
#include "AI/cTODDuskEvent.h"
#include "cd2/memory.h"
#include "fun_runtime/maths.h"
#include "GMan/cGameManager.h"
#include "rws/logic.h"
#include "SaveGame/cSaveGameManager.h"
#include "SaveGame/cSaveStream.h"
#include <math.h>

namespace Sim
{
    const Fun_Runtime::cClass &cTimeOfDay::RetClass() const
    {
        return *ms_pcTimeOfDayClass;
    }

    bool cTimeOfDay::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcTimeOfDayClass->IsA(c);
    }

    RWS::CAttributeHandler *cTimeOfDay::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cTimeOfDay;
    }

    const char *cTimeOfDay::RetClassName() const
    {
        return "cTimeOfDay";
    }

    const Fun_Runtime::cScriptTypeRegistration *cTimeOfDay::RetScriptTypeRegistration() const
    {
        return &g_cTimeOfDay;
    }
}

// Event getters occupy the addresses between cTimeOfDay's metadata getter and its class descriptor.
namespace AI
{
    const Fun_Runtime::cScriptTypeRegistration *cTODDuskEvent::RetScriptTypeRegistration() const
    {
        return &g_cTODDuskEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cTODDawnEvent::RetScriptTypeRegistration() const
    {
        return &g_cTODDawnEvent;
    }

    const Fun_Runtime::cScriptTypeRegistration *cTimePeriodChangedEvent::RetScriptTypeRegistration() const
    {
        return &g_cTimePeriodChangedEvent;
    }
}

namespace Sim
{

    Fun_Runtime::cClass &cTODNotification::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cTODNotificationClass = new Fun_Runtime::cClass(0x3FA, "cTODNotification", 0x1C);
        return *cTODNotificationClass;
    }

    Fun_Runtime::cClass &cTimeOfDay::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cTimeOfDayClass = new Fun_Runtime::cClass(0x3F9, "cTimeOfDay", 0x2B0);
        return *cTimeOfDayClass;
    }

    cTimeOfDay::~cTimeOfDay()
    {
        while (m_TODs.size() != 0)
            RemoveTimeOfDayEvent(m_TODs.begin()->RetID());
        ms_pInstance = NULL;
        SaveGame::Unregister(SaveGame::eSaveType_City, SaveGame::eSaveChunk_TimeOfDay, this);
        UnLinkMsg(RWS::iMsgRunningTick);
        UnLinkMsg(iMsgBeginPlay);
        UnRegisterMsg(iMsgTODDawn);
        UnRegisterMsg(iMsgTODDusk);
        TermReplicatedClass();
    }

    // CD2 0x82774748: the E3 console command advances the debug phase by one quarter.
    void TODE3Advance(void *, wchar_t *)
    {
        DoTODSetE3Phase((int)(gs_fPhase * 4.0f + 1.5f) & 3);
    }

    void TODForceUpdatePhase(void *, wchar_t *)
    {
        cTimeOfDay *timeOfDay = cTimeOfDay::ms_pInstance;
        if (timeOfDay && timeOfDay->RetNetRole() == eNR_Authority)
            timeOfDay->SetForceUpdatePhaseStep(!timeOfDay->RetForceUpdatePhaseStep());
    }

    void cTimeOfDay::SetPeriod(float fPeriod)
    {
        m_fPeriod = Fun_Runtime::Clamp(fPeriod, 0.05f, 1440.0f);
    }

    // CD2 0x82774DF0: script method "SetPhase"; the daylight test is inline in both uses.
    void cTimeOfDay::SetPhase(float fPhase)
    {
        m_fOldPhase = m_fPhase;
        m_fPhase = (float)fmod((double)fPhase, (double)Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1);
        if (IsPhaseDayTime(m_fOldPhase) || !IsPhaseDayTime(m_fPhase))
        {
            if (IsPhaseDayTime(m_fOldPhase) && !IsPhaseDayTime(m_fPhase))
                TriggerDusk();
        }
        else
        {
            TriggerDawn();
        }
    }

    bool cTimeOfDay::RemoveTimeOfDayEvent(unsigned int in_ID)
    {
        bool bRemoved = false;
        for (tTODs::iterator it = m_TODs.begin(); it != m_TODs.end(); ++it)
        {
            if (it->RetID() == in_ID)
            {
                UnRegisterMsg(it->RetEventID());
                bRemoved = true;
                m_TODs.erase(it);
                break;
            }
        }
        return bRemoved;
    }

    void cTimeOfDay::Pause(bool pause)
    {
        m_fOldPhase = m_fPhase;
        m_bActive = !pause;
    }

    void cTimeOfDay::UnPause()
    {
        m_bActive = true;
    }

    void cTimeOfDay::Save(SaveGame::cSaveStream *pStream)
    {
        pStream->WriteReal(m_fPhase);
        pStream->WriteUInt32(cTODNotification::ms_NextFreeID);
        pStream->WriteSimple<unsigned short>(static_cast<unsigned short>(m_TODs.size()));
        tTODs::iterator it = m_TODs.begin();
        tTODs::iterator itEnd = m_TODs.end();
        for (; it != itEnd; ++it)
            it->Save(pStream);
    }

    // CD2 0x82775730: RuffKing's field order and by-value writers.
    cTODNotification::cTODNotification(float time, bool repeat) : m_fTime(time), m_ID(ms_NextFreeID), m_bRepeat(repeat)
    {
        ms_NextFreeID++;
        m_NumDaysPassed = 0;
    }

    void cTODNotification::Save(SaveGame::cSaveStream *pStream)
    {
        pStream->WriteReal(m_fTime);
        pStream->WriteUInt32(m_ID);
        pStream->WriteInt8(m_bRepeat);
        pStream->WriteUInt32(m_NumDaysPassed);
    }

    // CD2 0x82775828: RuffKing's field IDs (forcing-to-day, phase, period, active, force phase).
    void cTimeOfDay::ReplicateInitialFields()
    {
        cReplicatedClass *pReplication = g_pActiveReplicationClass;
        pReplication->_AllocateBool(true, 0, sReplicatedField::WriteReliable);
        g_pActiveReplicationClass->_AllocateFloat(m_fPhase, 1, sReplicatedField::WriteReliable);
        g_pActiveReplicationClass->_AllocateFloat(m_fPeriod, 2, sReplicatedField::WriteReliable);
        pReplication->_AllocateBool(m_bActive, 3, sReplicatedField::WriteReliable);
        pReplication->_AllocateBool(m_bForceUpdatePhaseStep, 4, sReplicatedField::WriteReliable);
        m_ForceReliableThisFrame = 1;
    }

    // RuffKing's; CD2 has no out-of-line copy: ReplicateFieldsRead (0x827759B8) expands both.
    inline float cTimeOfDay::RetPhaseDelta(float fOld, float fNew)
    {
        if (!m_bActive)
            return 0.0f;
        if (fNew >= fOld)
            return fNew - fOld;
        return (1.0f - fOld) + fNew;
    }

    inline void cTimeOfDay::FixupPhase(float fCurrentPhase, float fNewPhase)
    {
        float fDelta = RetPhaseDelta(m_fOldPhase, fCurrentPhase);
        m_fOldPhase = fNewPhase - fDelta;
        if (m_fOldPhase < 0.0f)
            m_fOldPhase += 1.0f;
    }

    // CD2 0x827759B8: RuffKing's. A phase the host forces is set as it is; another keeps the frame's phase step, by
    // moving the old phase as far behind the new one as it was behind the current one.
    void cTimeOfDay::ReplicateFieldsRead()
    {
        bool bForcing = false;
        bool bForced = ReplicateBool(&bForcing, 0);
        float fPhase = m_fPhase;
        bool bPhase = ReplicateFloat(&fPhase, 1);
        ReplicateFloat(&m_fPeriod, 2);
        ReplicateBool(&m_bActive, 3);
        ReplicateBool(&m_bForceUpdatePhaseStep, 4);
        if (bPhase)
        {
            if (bForced)
            {
                SetPhase(fPhase);
            }
            else
            {
                FixupPhase(m_fPhase, fPhase);
                float fOldPhase = m_fOldPhase;
                SetPhase(fPhase);
                m_fOldPhase = fOldPhase;
            }
        }
    }

    const Fun_Runtime::cClass *cTODNotification::ms_pcTODNotificationClass = &cTODNotification::StaticCreateClass();

    // CD2 0x83002028: script metadata parent, distinct from the four-byte C++ registered-class base.
    static Fun_Runtime::cInheritanceRegistrar cTODNotificationcScriptHostInheritRegistrar(
        cTODNotification::StaticCreateClass(), Fun_Runtime::cScriptHost::StaticCreateClass());

    const Fun_Runtime::cClass *cTimeOfDay::ms_pcTimeOfDayClass = &cTimeOfDay::StaticCreateClass();

    // CD2 0x830020B8: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cTimeOfDaycScriptHostInheritRegistrar(
        Sim::cTimeOfDay::StaticCreateClass(), Fun_Runtime::cScriptHost::StaticCreateClass());

    // CD2 0x83002120: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cTimeOfDaycDebugPageHandlerInheritRegistrar(
        Sim::cTimeOfDay::StaticCreateClass(), GDb::cDebugPageHandler::StaticCreateClass());

    static RWS::CClassFactory::CRegistrar cTimeOfDayRegistrar(
        "cTimeOfDay", cTimeOfDay::MakeNew, 0x2B0, false);
}

Fun_Runtime::cScriptTypeRegistrar<Sim::cTimeOfDay> g_cTimeOfDay("cTimeOfDay", "cScriptHost"); // global at 0x838518A0
