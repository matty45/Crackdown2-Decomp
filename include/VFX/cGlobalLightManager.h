#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cGlobalLightManager (Crackdown 2). Base cNonGameBase and, at +0x7C, the four-byte GDb::cDebugPageHandler
// interface, as CD2's constructor stores that base's vtable there (0x827FB998 stores 0x821551C0 at +0x7C).
// RetClassName (0x827FB028) is slot 11 of the vtable at 0x82155060, as cNonGameBase's RetClassName.
// Field offsets below are CD2's own: the constructor initialises the critical section at 0x80, the two light vectors at
// 0xA0/0x3AB0, the night flag at 0x42C0, and the 512 occlusion records at 0x42C8; AddOccludedLight (0x827FC2F0) scans
// their m_bUsed byte and RemoveOccludedLight (0x827FC3B0) clears the record.
#ifndef VFX_CGLOBALLIGHTMANAGER_H
#define VFX_CGLOBALLIGHTMANAGER_H

#include <xtl.h>
#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/vectorip.h"
#include "fun_runtime/vector.h"
#include "fun_runtime/map.h"
#include "fun_runtime/string.h"
#include "fun_runtime/randgen.h"
#include "VFX/cGlobalLight.h"

namespace Equip
{
    // CD2 0x827FBF30: looks a light-type name up in the manager's map (free function, no manager `this`).
    // CD2's name (IDA); the reference build has the same lookup as cGlobalLightManager::RetLightIndex.
    char LookupLightID(const char *name);
}

namespace VFX
{
    class cShader;
    class cLightData;
    class cAfterlightBase;
    // RuffKing declares this a manager member; CD2's body (0x827FC650) takes only the light and reads ms_pSingleton,
    // so the original is a free function.
    bool RemoveGlobalLight(cGlobalLight *pLight);
    class cGlobalLightManager : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcGlobalLightManagerClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // CD2's own overrides, 0x827FAFD0 and 0x8235B470: the table of the debug-page interface (0x821551C0) reaches both
        // through thunks that go back to this class's registered-class base at 0x30.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        // CD2 0x827FBD60 (slot 1 of the table at 0x82155060): forwards to the base's handler; the linker folded
        // the identical overrides of many classes into this copy.
        virtual void HandleAttributes(const RWS::CAttributePacket &packet);
        virtual bool HandleDataInNewDesignBuild() { return true; }      // slot 9: 0x8288FB78
        // CD2 0x827FBC88: builds the five-entry occlusion vertex declaration (name ours; the constructor calls it).
        void InitializeOcclusionVertexDecl();
        // RuffKing's name; CD2 0x827FBFC8 takes a light of the type from the pool (static: its callers pass no `this`).
        static void GetLight(cGlobalLight **pLight, char nType);
        // RuffKing's; CD2 has no copy of it and expands it in every caller: GetLight, then the function below. Static here:
        // the callers read ms_pSingleton only for the second call.
        static void InitOccludedLight(cGlobalLight **pLight, char nType);
        // CD2 0x827FC4A8 (name ours; part of InitOccludedLight in RuffKing): registers the light as occluded, or returns it
        // to the pool when no slot is free.
        void AddOccludedLightOrFree(cGlobalLight **pLight);
        // CD2 0x827FC270: releases the concrete afterlight selected by the light data's m_Mode.
        void TermAfterLight(cAfterlightBase **pAfterLight, const cLightData *pData);
        // CD2 0x827FC500: removes the light's occlusion record, terminates its after-light and returns it to the pool,
        // clearing the caller's pointer. The CD2 caller passes only the pointer-to-pointer (no `this`), so the
        // reference build's non-static cGlobalLightManager::ReturnLight is modelled here as a static member.
        static void ReturnLight(cGlobalLight **pLight);
        // RuffKing's inline accessor (three assertions there, all on nIndex and the element). The element is read by the
        // base vector's operator[], as RemoveGlobalLight's and RemoveAllLights' registers show; the lights' own
        // functions index m_vLightData itself, through cVector's operator[].
        const cLightData *RetLightData(char nIndex) const { return m_vLightData.MyBase::operator[](nIndex); }
        // CD2 0x827FC730: releases every light's after-light, resets the 512 occlusion records and clears both vectors.
        void RemoveAllLights();
        // Reserves the first free occlusion slot (or -1). Inline in CD2: it expands into AddOccludedLight.
        __forceinline short GetOccludedLightIndex()
        {
            for (int i = 0; i < 512; ++i)
            {
                if (!ms_pSingleton->m_aOcclusionData[i].m_bUsed)
                {
                    ms_pSingleton->m_aOcclusionData[i].m_bUsed = true;
                    return (short)i;
                }
            }
            return -1;
        }
        // RuffKing's name: frees an occlusion slot. Inline in CD2: it expands into RemoveOccludedLight.
        inline void ReturnOccludedLightIndex(short nIndex)
        {
            m_aOcclusionData[nIndex].m_fFractionVisible = 0.0f;
            m_aOcclusionData[nIndex].m_bUsed = false;
            m_aOcclusionData[nIndex].m_bIssued = false;
            m_aOcclusionData[nIndex].m_bReady = false;
        }
    public:
        // Out of line: CD2 0x827FB998 (MakeNew calls it).
        cGlobalLightManager();
        // CD2 0x83801524 (SetOccluded reads it before the add/remove calls; cLandVehicle::AddVehicleLights 0x826C2170
        // tests it first). RuffKing: VFX::g_pGlobalLightManager.
        static cGlobalLightManager *ms_pSingleton;
        // CD2's tOcclusionData: one D3D query per occlusion slot. The constructor zeroes m_bIssued/m_bUsed/m_bReady
        // and stores 0.0f at m_fFractionVisible.
        struct tOcclusionData
        {
            D3DQuery *m_pQuery;         // 0x0
            float m_fFractionVisible;   // 0x4
            bool m_bIssued;             // 0x8
            bool m_bUsed;               // 0x9
            bool m_bReady;              // 0xA
        };

    private:
        friend class cGlobalLight;
        friend bool RemoveGlobalLight(cGlobalLight *pLight);
        friend char Equip::LookupLightID(const char *name);
        // RuffKing names; CD2 0x827FC2F0/0x827FC3B0 take the light and return whether it was added/removed.
        bool AddOccludedLight(cGlobalLight *pLight);
        bool RemoveOccludedLight(cGlobalLight *pLightToRemove);

        // RuffKing's static cVector<cLightData *>: CD2's light-type table at 0x838FF76C (begin/end), which
        // RemoveGlobalLight (0x827FC650) indexes by the light's m_nType.
        static Fun_Runtime::cVector<cLightData *> m_vLightData;
        // RuffKing's name-to-index map: CD2's map object at 0x838FF75C, read by RetLightIndex (0x827FBF30) and
        // written by RegisterLightData (0x827FBD68). The key is the wide Fun_Runtime::cString.
        typedef Fun_Runtime::cMap<Fun_Runtime::cString, signed char> cLightDataMap;
        static cLightDataMap m_LightDataMap;
        // CD2 0x838FF74C: the pulse/flash generator SetMode (0x827FB598) steps and the render pass also uses.
        // Both users are in this translation unit, so the reference's file-scope object is a static member here.
        static Fun_Runtime::cRandGen ms_RandGen;

        _RTL_CRITICAL_SECTION m_blEntry;                              // 0x80
        Fun_Runtime::cVectorip<cGlobalLight *, 3712> m_vLights;       // 0xA0
        Fun_Runtime::cVectorip<cGlobalLight *, 512> m_vOccludedLights; // 0x3AB0
        bool m_bNightTime;                                            // 0x42C0
        unsigned int m_nToDTransitionTime;                            // 0x42C4
        tOcclusionData m_aOcclusionData[512];                         // 0x42C8
        D3DTexture *m_pTexture;                                       // 0x5AC8
        // Descriptive name ours: CD2 0x827FBC88 builds the occlusion vertex declaration and stores
        // CreateRopeVertexDecl's D3DVertexDeclaration* here.
        D3DVertexDeclaration *m_pOcclusionVertexDecl;                 // 0x5ACC
        cShader *m_pShader;                                           // 0x5AD0
        unsigned char m_unmodelled5AD4[0x5AE0 - 0x5AD4];              // 0x5AD4

        CD2_LAYOUT_CHECKS(cGlobalLightManager, CD2_SIZE(cGlobalLightManager, 0x5AE0)
            CD2_OFFSET(cGlobalLightManager, m_blEntry, 0x80)
            CD2_OFFSET(cGlobalLightManager, m_vLights, 0xA0)
            CD2_OFFSET(cGlobalLightManager, m_vOccludedLights, 0x3AB0)
            CD2_OFFSET(cGlobalLightManager, m_bNightTime, 0x42C0)
            CD2_OFFSET(cGlobalLightManager, m_nToDTransitionTime, 0x42C4)
            CD2_OFFSET(cGlobalLightManager, m_aOcclusionData, 0x42C8)
            CD2_OFFSET(cGlobalLightManager, m_pTexture, 0x5AC8)
            CD2_OFFSET(cGlobalLightManager, m_pOcclusionVertexDecl, 0x5ACC))
    };

    // CD2 0x83801528, which the constructor stores after ms_pSingleton (RuffKing's name).
    extern cGlobalLightManager *g_pGlobalLightManager;
}

#endif // VFX_CGLOBALLIGHTMANAGER_H
