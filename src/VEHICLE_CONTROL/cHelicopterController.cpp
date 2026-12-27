// VEHICLE_CONTROL/cHelicopterController.cpp: cHelicopterController of Crackdown 2.
// Measurement batch 2 (2026-10-23, Sonnet 5.5): 17 functions byte-exact, 1 tracked as work in progress
// (config/matched_functions.json). Unknown bases and callees are stand-ins named in the header; out-of-line
// callees without a known name are declared as Ext_<address>.
// VEHICLE_CONTROL/cHelicopterController.cpp: AI helicopter flight controller (measurement batch 2).

// Ret_OK and Ret_FAIL (fun_runtime/retval.h): this file's copies are at 0x8385253C and 0x8320731C

// Header constants: CD2's initializer run for this object shows these headers' constants in this order. RuffKing's
// object gets them through its other headers (docs/matching-notes.md, "Header constants"); included directly here.
#include "PHYSICS/physicsconsts.h"
#include "PHYSICS/physicsproject.h"
#include "CHARACTER/characterconsts.h"
#include "CHARACTER/cCharacterController.h"
#include "CHARACTER/cRagdollProfile.h"
#include "AI/aiconstants.h"
#include "gom/proto_registrar.h"
#include "fun_runtime/inheritance_registrar.h"
#include "VEHICLE_CONTROL/cHelicopterController.h"
#include "fun_runtime/vec2_functions.h"
#include "Vehicle/cHelicopter.h"
#include "rws/classfactory.h"
#include "cd2/memory.h"
#include <new>
#include <math.h>

namespace VEHICLE_CONTROL
{
    const char *const cHelicopterController::pcHelicopterControllerClassID = "cHelicopterController";

    RWS::CAttributeHandler *cHelicopterController::MakeNew(const RWS::CAttributePacket &packet, bool)
    {
        return new cHelicopterControllerPrototype(packet);
    }

    const char *cHelicopterController::RetClassName() const
    {
        return pcHelicopterControllerClassID;
    }

    RWS::CAttributeHandler *cHelicopterController::SpawnFromPrototype(GOM::cObjectPrototype *proto, void *mem)
    {
        return new (mem) cHelicopterController;
    }

    float cHelicopterController::GetSpeedLimit()
    {
        return m_fMaxSpeed;
    }

    void cHelicopterController::ResetSpeedLimit()
    {
        m_fMaxSpeed = m_fDefaultMaxSpeed;
    }

    Fun_Runtime::cClass &cHelicopterController::StaticCreateClass()
    {
        static Fun_Runtime::cClass *pClass = new Fun_Runtime::cClass(2399, "cHelicopterController", 2240);
        return *pClass;
    }

    void cHelicopterController::SetSpeedLimit(float f)
    {
        m_fMaxSpeed = f;
    }

    Fun_Runtime::RetVal cHelicopterController::Term()
    {
        cVehicleController::Term();
        return Ret_OK;
    }

    void cHelicopterController::AssignVehicle(Vehicle::cVehicle *pVehicle)
    {
        m_pVehicle = pVehicle;
        Vehicle::cHelicopter *pHeli = (pVehicle && pVehicle->IsA(*Vehicle::cHelicopter::ms_pcHelicopterClass))
            ? static_cast<Vehicle::cHelicopter *>(pVehicle) : 0;
        float f = pHeli->m_pHeliPrototype->m_fMaxThrustVelo;
        m_pVehicleRaw = pVehicle;
        m_fDefaultMaxSpeed = f;
    }

    cHelicopterController::cHelicopterController()
    {
        m_bFlag7D = true;
        m_bFlag7C = true;
        m_iCurrentWaypoint = -1;
        m_bTransitionToSimpleWhenPossible = true;
        m_fMaxSpeed = 100.0f;
        m_bTransitionToPhysicalWhenPossible = true;
        m_fMinControlCalcDist = 0.001f;
        m_bMaintainHeadingInSimple = false;
        m_fMinYawCalcDist = 3.0f;
        m_fStrafeControlCapability = 0.7f;
        m_fPitchControlCapability = 0.7f;
        m_fYawControlCapability = 0.7f;
        m_fLiftControlCapability = 1.0f;
        m_fCubicFractionalLookahead = 0.6f;
        m_fMaxLookAhead = 50.0f;
        m_fMinLookAhead = 35.0f;
        m_fLookaheadTweak = 2.0f;
        m_fYawOnlyNoThrustLimit = 0.5f;
        m_fMaxStrafeControlDist = 1.0f;
        m_fMaxPitchControlDist = 1.0f;
        m_fMaxLiftControlDist = 2.0f;
        m_fMinYawDotRatio = 0.5f;
        m_fHeightOffset = 0.0f;
    }

    static RWS::CClassFactory::CRegistrar cHelicopterControllerRegistrar(
        "cHelicopterController", cHelicopterController::MakeNew, 2240, false);

    Fun_Runtime::RetVal cHelicopterController::Init(GOM::cObjectPrototype *pPrototype)
    {
        SetSpeedLimit(25.0f);
        int cur = Ret_OK;
        if (cur != cVehicleController::Init(pPrototype))
            return Ret_FAIL;
        return Ret_OK;
    }

    Fun_Runtime::RetVal cHelicopterController::cHelicopterControllerPrototype::Init(const RWS::CAttributePacket &)
    {
        return Ret_OK;
    }

    Fun_Runtime::Vec3 CRouteData::GetWaypoint(int iWaypoint) const
    {
        const Fun_Runtime::Vec3 *pWaypoint;
        if (m_nSlotsUsed == 0)
            pWaypoint = m_aWaypoints;
        else
        {
            int nSlots = m_nSlotsUsed;
            int nSlot = iWaypoint % nSlots;
            if (nSlot < 0)
                nSlot = nSlot + m_nSlotsUsed;
            pWaypoint = &m_aWaypoints[nSlot];
        }
        return Fun_Runtime::Vec3(pWaypoint->x, pWaypoint->y, pWaypoint->z);
    }

    Vec3f cPointVector::GetWrapped(int idx) const
    {
        int i = idx;
        if (idx < 0)
            i = size() + idx;
        if (idx >= size())
            i -= size();
        const Vec4f *p = m_pBegin + i;
        Vec3f r;
        r.x = p->x;
        r.y = p->y;
        r.z = p->z;
        return r;
    }

    Fun_Runtime::Vec3 GetOwnerPosition(const cPosRef *ref)
    {
        return ref->m_pOwner->m_Provider.GetPosition();
    }

    template <class T> inline const T &Clamp(const T &v, const T &lo, const T &hi)
    {
        if (v > hi)
            return hi;
        if (v >= lo)
            return v;
        return lo;
    }

    // The cross product of the two unit vectors, the first one turned by 90 degrees.
    float CRouteData::SinEnclosedAngle(const Fun_Runtime::Vec2 &v1, const Fun_Runtime::Vec2 &v2)
    {
        float ax = v1.x;
        float ay = v1.y;
        float c = v2.y * -ax + v2.x * ay;
        return Clamp(c, -g_fCrossLimit, g_fCrossLimit);
    }

    void CRouteData::Vec3ToVec2(const Fun_Runtime::Vec3 *v3, Fun_Runtime::Vec2 *v2, bool normalize)
    {
        v2->Set(v3->x, v3->z);
        if (normalize)
        {
            if (LengthSq(*v2) < 0.01f)
                *v2 = Fun_Runtime::Vec2(0.0f, 0.0f);
            else
                *v2 = *v2 / sqrtf(v2->x * v2->x + v2->y * v2->y);
        }
    }

    const Fun_Runtime::cClass *cHelicopterController::ms_pcHelicopterControllerClass = &cHelicopterController::StaticCreateClass();

    const Fun_Runtime::cClass &cHelicopterController::RetClass() const
    {
        return *ms_pcHelicopterControllerClass;
    }

    bool cHelicopterController::IsA(const Fun_Runtime::cClass &c) const
    {
        return ms_pcHelicopterControllerClass->IsA(c);
    }

    // CD2 0x83005708: runtime class inheritance registration.
    static Fun_Runtime::cInheritanceRegistrar cHelicopterControllercVehicleControllerInheritRegistrar(
        VEHICLE_CONTROL::cHelicopterController::StaticCreateClass(), VEHICLE_CONTROL::cVehicleController::StaticCreateClass());

    // CD2 0x830057C0: register the class descriptor and placement factory.
    static GOM::cProtoRegistrar cHelicopterControllerSpawningRegistrar(
        cHelicopterController::StaticCreateClass(), cHelicopterController::SpawnFromPrototype);
}
