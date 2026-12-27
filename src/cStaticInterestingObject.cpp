// src/cStaticInterestingObject.cpp
//
// Class: cStaticInterestingObject (namespace: unknown). The address range and the evidence for it are in
// config/splits.txt; the class is in neither later build, so its layout comes from CD2's code alone
// (include/unknown/cStaticInterestingObject.h). The open functions:
//     py -I tools/cd2.py tasks src/cStaticInterestingObject.cpp

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "rws/classfactory.h"
#include "unknown/cStaticInterestingObject.h"
#include "fun_runtime/inheritance_registrar.h"
#include "cd2/memory.h"
#include "fun_runtime/script_type_registrar.h"
#include "unknown/InterestingObjectManager.h"
#include "unknown/cScriptManager.h"
#include "rws/msg.h"
#include "rws/systemcommands.h"
#include "AI/cAiManager.h"
#include "AI/cLogicalGraph.h"
#include "AI/cNavigationManager.h"
#include "AI/cPedestrianNode.h"
#include "Kaim/CFindNearestData.h"
#include "Kaim/CSpatialGraph.h"
#include "CHARACTER/cCharacter.h"
#include "fun_runtime/const_script_method.h"
#include "fun_runtime/pointer_list_impl.h"

// CD2 0x82456188 (narrow basic_string(const char *)) and 0x82438A70 (its three-argument assign) are the shared
// out-of-line instantiations; HandleAttributes calls both for the script file's name.
extern template std::basic_string<char, std::char_traits<char>, Fun_Runtime::cAllocator<char> >::basic_string(const char *);

namespace unknown
{
    static Fun_Runtime::cInheritanceRegistrar cStaticInterestingObjectcInterestingObjectInheritRegistrar(
        cStaticInterestingObject::StaticCreateClass(), cInterestingObject::StaticCreateClass());

    static Fun_Runtime::cScriptTypeRegistrar<cStaticInterestingObject> cStaticInterestingObjectScriptRegistrar(
        "cStaticInterestingObject", "cInterestingObject");

    const Fun_Runtime::cClass *cStaticInterestingObject::ms_pcStaticInterestingObjectClass = &cStaticInterestingObject::StaticCreateClass();

    Fun_Runtime::cClass &cStaticInterestingObject::StaticCreateClass()
    {
        static Fun_Runtime::cClass *cStaticInterestingObjectClass = new Fun_Runtime::cClass(0x3EB, "cStaticInterestingObject", 0xC0);
        return *cStaticInterestingObjectClass;
    }

    static RWS::CClassFactory::CRegistrar cStaticInterestingObjectRegistrar(
        "cStaticInterestingObject", cStaticInterestingObject::MakeNew, 0xC0, false);

    RWS::CAttributeHandler *cStaticInterestingObject::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cStaticInterestingObject;
    }

    const char *cStaticInterestingObject::RetClassName() const
    {
        return "cStaticInterestingObject";
    }

    const Fun_Runtime::cClass &cStaticInterestingObject::RetClass() const
    {
        return *ms_pcStaticInterestingObjectClass;
    }

    bool cStaticInterestingObject::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcStaticInterestingObjectClass->IsA(c);
    }

    const Fun_Runtime::cScriptTypeRegistration *cStaticInterestingObject::RetScriptTypeRegistration() const
    {
        return &cStaticInterestingObjectScriptRegistrar;
    }

    Fun_Runtime::Vec3 cStaticInterestingObject::RetScriptPosition() const
    {
        return m_Matrix.GetPos();
    }

    Fun_Runtime::OldVec3 cStaticInterestingObject::RetDirection() const
    {
        return m_Matrix.m_At;
    }
}

namespace Fun_Runtime
{
    // Slot 0 of this descriptor's table (0x82102320) is CD2 0x8243EBD8, the one invocation body the linker kept for the
    // const methods returning an OldVec3 (it pushes the result as a Vec3 table through 0x82772070). It lies outside the
    // scaffolded sources, so this instance is only declared here.
    template <>
    int cConstScriptMethod<unknown::cStaticInterestingObject, OldVec3>::Invoke(lua_State *);

    // CD2 0x82455818: the script-method registrar.
    template <>
    void cScriptTypeRegistrar<unknown::cStaticInterestingObject>::RegisterMethods()
    {
        m_lMethods.push_back(CreateConstScriptMethod("RetDirection", &unknown::cStaticInterestingObject::RetDirection));
    }
}

namespace unknown
{
    cStaticInterestingObject::cStaticInterestingObject()
    {
        LinkMsg(iMsgScriptManagerBeginPlay, 0, 0x8000);
    }

    cStaticInterestingObject::~cStaticInterestingObject()
    {
        InterestingObjectManager *pManager = InterestingObjectManager::ms_pInstance;
        if (pManager)
        {
            // CD2 narrows ID - 1 to 16 bits before indexing (addis/subi/clrlwi).
            unsigned short nIndex = m_nID - 1;
            cStaticInterestingObject *&pEntry = pManager->m_vStaticObjects[nIndex];
            pEntry->MarkNearbyPedestrianNodes(false);
            pEntry = 0;
        }
        UnLinkMsg(iMsgScriptManagerBeginPlay);
    }

    static inline Kaim::CVector ToKaimVector(const Fun_Runtime::Vec3 &vec)
    {
        return Kaim::CVector(vec.x, vec.y, vec.z);
    }

    void cStaticInterestingObject::MarkNearbyPedestrianNodes(bool bMark)
    {
        AI::cLogicalGraph *pGraph = AI::cAiManager::Instance()->RetNavigationManager()->RetGlobalLogicalGraph(AI::eGG_Pedestrian);
        if (!pGraph)
            return;

        Kaim::CSpatialGraph *pSpatialGraph = pGraph->RetSpatialGraph();
        float fRange = m_fRange;
        if (fRange != Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0)
        {
            unsigned short nID = 0;
            if (bMark)
                nID = m_nID;
            int *pVertices = 0;
            int nNumVertices = pGraph->RetFindNearestData()->FindVertices(
                ToKaimVector(RetScriptPosition()), fRange, pVertices);
            for (int i = 0; i < nNumVertices; ++i)
            {
                AI::cLogicalNode *pNode = pGraph->RetNode(pSpatialGraph->GetVertex(pVertices[i])->GetId());
                if (pNode->RetType() == AI::cLogicalNode::TYPE_PEDESTRIAN_NODE)
                    static_cast<AI::cPedestrianNode *>(pNode)->SetInterestingObjectID(nID);
            }
        }
    }

    void cStaticInterestingObject::HandleAttributes(const RWS::CAttributePacket &attr)
    {
        RWS::CAttributeHandler::HandleAttributes(attr);

        // Both loops are `while` loops: c2 takes the code behind a `for` loop for five times as hot as the code before it,
        // and behind two of them the whole program expands the string's constructor, which CD2 calls.
        RWS::CAttributeCommandIterator it(attr, "cStaticInterestingObject");
        const char *szScriptFile = 0;
        while (!it.IsFinished())
        {
            switch (it->GetCommandId())
            {
            case CMD_ScriptFile:
                szScriptFile = it->GetAs_char_ptr();
                break;
            }
            ++it;
        }

        RWS::CAttributeCommandIterator itSystem(attr, RWS::CSystemCommands::pCSystemCommandsClassID);
        while (!itSystem.IsFinished())
        {
            switch (itSystem->GetCommandId())
            {
            case RWS::CSystemCommands::CMD_LoadMatrix:
                m_Matrix = itSystem->GetAs_Mtx();
                break;
            }
            ++itSystem;
        }

        // CD2 stores the offset's x, y and z only and adds all four words of it, so it is an OldVec3 added as it stands: a
        // Vec3, or an OldVec3 converted to one, would have w = 1.
        m_Matrix.SetPos(m_Matrix.GetPos()
            + reinterpret_cast<const Fun_Runtime::Vec3 &>(Fun_Runtime::OldVec3(0.0f, 0.9f, 0.0f)));
        m_strScriptFile = szScriptFile;
    }

    void cStaticInterestingObject::HandleEvents(RWS::CMsg &msg)
    {
        if (msg.Id == iMsgScriptManagerBeginPlay)
        {
            InterestingObjectManager *pManager = InterestingObjectManager::ms_pInstance;
            if (pManager->m_vStaticObjects.size() < 128)
                pManager->m_vStaticObjects.push_back(this);
            m_nID = ++pManager->m_nLastStaticObjectID;
            RunScriptFile(m_strScriptFile.c_str(), "");
            m_strScriptFile.clear();
            MarkNearbyPedestrianNodes(true);
        }
    }

    bool cStaticInterestingObject::IsCharacterInRadius(CHARACTER::cCharacter *pCharacter, float fRadiusSq)
    {
        __vector4 vDiff = __vsubfp(pCharacter->RetPosition().v, RetScriptPosition().v);
        if (fRadiusSq > __vmsum3fp(vDiff, vDiff).x)
            return true;
        return false;
    }

    void cStaticInterestingObject::Destruct()
    {
        this->~cStaticInterestingObject();
    }
}
