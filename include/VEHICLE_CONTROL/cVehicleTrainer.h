// VEHICLE_CONTROL::cVehicleTrainer (STAND-IN): names and order from RuffKing and Burn. CD2 allocates 0x3C0 bytes for it in
// the game's start-up code (0x825D21AC); its constructor (0x827832E0) starts the stage at END_TRAINING (9) and stores the
// table 0x8214C264, the vehicle names' empty vector at 8, the empty route name at 0x40, the training path at 0x5C, the
// phantom at 0x80 (table 0x8214BE10) and the safe pointer at 0x370, which is Burn's layout with RuffKing's two members
// between m_pfloor and m_TrackStartPos. CD2's class has no cDebugPageHandler base.
#ifndef VEHICLE_CONTROL_CVEHICLETRAINER_H
#define VEHICLE_CONTROL_CVEHICLETRAINER_H

#include "VEHICLE_CONTROL/cCustomVehiclePhantom.h"
#include "VEHICLE_CONTROL/cTrainingRouteData.h"
#include "cd2/layout.h"
#include "fun_runtime/safedeletablepointer.h"
#include "fun_runtime/string.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/vector.h"
#include "rws/eventhandler.h"

class cGameBase;
class hkRigidBody;

namespace Vehicle
{
    class cLandVehicle;
}

namespace VEHICLE_CONTROL
{
    class cVehicleTrainer : public RWS::CEventHandler
    {
    public:
        enum etTrainingSteps
        {
            ENTRY = 0,
            READY,
            MOVE_CHARACTER,
            STEP1_SPAWN,
            STEP_ON_GROUND,
            STEP_ACCEL_TEST,
            STEP2_TRAIN,
            STEP3_SAVE,
            STEP4_NEXT,
            END_TRAINING
        };

        virtual void HandleEvents(RWS::CMsg &pMsg);

    protected:
        cVehicleTrainer();
        virtual ~cVehicleTrainer();

    private:
        void Terminate();

        etTrainingSteps m_eTrainingStage;
        Fun_Runtime::cVector<Fun_Runtime::cString> m_vVehicleNames;
        Vehicle::cLandVehicle *m_pCurrentVehicle;
        unsigned int m_nCurrentVehicle;
        int m_nPrevNearestWaypoint;
        int m_nFrontWPIdx;
        int m_nTransformLevel;
        Fun_Runtime::Vec3 m_PrevVel;
        Fun_Runtime::cString m_sTrainingRoute;
        cTrainingRouteData m_TrainingPath;
        unsigned char m_nNumTrainingLaps;
        unsigned char m_nNumLaps;
        bool m_bRecording;
        bool m_bPlaybackMode;
        bool m_bScanForVehiclePrototypes;
        bool m_bLoadFromPatrolRoute;
        float m_nTimer;
        bool m_bOriginalMode;
        hkRigidBody *m_pfloor;
        cCustomVehiclePhantom m_VehiclePhantom;
        Fun_Runtime::cSafeDeletablePointer<cGameBase> m_pObject;
        Fun_Runtime::Vec3 m_TrackStartPos;
        float m_fLateralAccel;
        float m_fBrakeAccel;
        float m_fTime;
        unsigned char m_nAccelTestStage;
        Fun_Runtime::Vec3 m_vLastPos;
        float m_fStuckTimer;
        float m_fStuckLimit;
        float m_fStuckDistanceTolerance;

        CD2_LAYOUT_CHECKS(cVehicleTrainer,
            CD2_SIZE(cVehicleTrainer, 0x3C0)
            CD2_OFFSET(cVehicleTrainer, m_eTrainingStage, 0x4)
            CD2_OFFSET(cVehicleTrainer, m_vVehicleNames, 0x8)
            CD2_OFFSET(cVehicleTrainer, m_PrevVel, 0x30)
            CD2_OFFSET(cVehicleTrainer, m_sTrainingRoute, 0x40)
            CD2_OFFSET(cVehicleTrainer, m_TrainingPath, 0x5C)
            CD2_OFFSET(cVehicleTrainer, m_pfloor, 0x7C)
            CD2_OFFSET(cVehicleTrainer, m_VehiclePhantom, 0x80)
            CD2_OFFSET(cVehicleTrainer, m_pObject, 0x370)
            CD2_OFFSET(cVehicleTrainer, m_TrackStartPos, 0x380)
            CD2_OFFSET(cVehicleTrainer, m_vLastPos, 0x3A0)
            CD2_OFFSET(cVehicleTrainer, m_fStuckTimer, 0x3B0))
    };
}

#endif // VEHICLE_CONTROL_CVEHICLETRAINER_H
