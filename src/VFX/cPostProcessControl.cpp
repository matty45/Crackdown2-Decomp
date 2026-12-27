#include "VFX/cPostProcessShaders.h"
#include "rws/classfactory.h"
#include "VFX/cPostProcessControl.h"
#include "VFX/cPostProcess.h"
#include "cd2/memory.h"

// RuffKing's (postprocess.cpp); CD2 0x8377D190, five slots that cPostProcess::Initialize resets.
struct TPostProcessSlot
{
    float arrInputMinMax[2];    // 0x0
    float arrOutputMinMax[2];   // 0x8
    float fGamma;               // 0x10
    float fContrast;            // 0x14
    float fSaturation;          // 0x18
    unsigned long TintColor;    // 0x1C
};
static TPostProcessSlot g_arrSlots[5];

// RuffKing's name; CD2 0x838012E0.
static VFX::cPostProcess *g_sPostProcessInstance = 0;

namespace VFX
{
    RWS::CAttributeHandler *cPostProcessControl::MakeNew(const RWS::CAttributePacket &attr, bool)
    {
        return new cPostProcessControl(attr);
    }

    const char *cPostProcessControl::RetClassName() const
    {
        return "cPostProcessControl";
    }

    static RWS::CClassFactory::CRegistrar cPostProcessControlRegistrar(
        "cPostProcessControl", cPostProcessControl::MakeNew, 0x1c, false);

    cPostProcess *cPostProcess::GetInstance()
    {
        if (g_sPostProcessInstance)
            return g_sPostProcessInstance;
        g_sPostProcessInstance = new cPostProcess;
        g_sPostProcessInstance->Initialize();
        return g_sPostProcessInstance;
    }

    // CD2 0x827DB7A8.
    int cPostProcess::Initialize()
    {
        for (int i = 0; i < 5; ++i)
        {
            g_arrSlots[i].arrInputMinMax[0] = 0.0f;
            g_arrSlots[i].TintColor = 0xFFFFFFFF;
            g_arrSlots[i].arrInputMinMax[1] = 255.0f;
            g_arrSlots[i].arrOutputMinMax[0] = 0.0f;
            g_arrSlots[i].arrOutputMinMax[1] = 255.0f;
            g_arrSlots[i].fSaturation = 0.0f;
            g_arrSlots[i].fContrast = 1.0f;
            g_arrSlots[i].fGamma = 1.0f;
        }
        m_pShader = new cShader_PostProcess;
        m_pSimpleShader = new cShader_PostProcess_Simple;
        return 1;
    }

    cPostProcess::~cPostProcess()
    {
        Destroy();
    }

    // Forced inline: CD2's deleting destructor (0x827DBE30) contains this body. As in cPostProcessEffectsControl, CD2
    // calls GetInstance first and then tests the singleton itself, not the returned pointer.
    __forceinline cPostProcessControl::~cPostProcessControl()
    {
        cPostProcess::GetInstance();
        if (g_sPostProcessInstance)
        {
            delete g_sPostProcessInstance;
            g_sPostProcessInstance = 0;
        }
        UnLinkMsg(RWS::iMsgRunningTick);
    }
}
