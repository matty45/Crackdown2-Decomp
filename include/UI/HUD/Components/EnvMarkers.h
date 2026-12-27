// UI::HUD::EnvMarkers (Crackdown 2): STAND-IN for the mission-marker functions only. Names and signatures from
// RuffKing's UI/HUD/Components/EnvMarkers.h (envmarkers.cpp: AddMissionMarker 0x82AC3B70, RemoveMissionMarker
// 0x82AC1AE0). No source file covers CD2's copies:
//  - 0x828DAAF0 returns true after adding, unless the type-1 lookup MarkerLists::FindMarker (0x82369320) finds one, a
//    0x60-byte marker (RuffKing's cMissionMarker size; table 0x82167538, whose slot 7 returns the spawn point at +0x50)
//    to the type-1 add buffer at 0x83A042D8;
//  - 0x82227C78 looks the type-1 marker up and sets its +0x3D byte (RuffKing's cGeneralMarker::m_bMarkedForDeletion),
//    returning whether it found one. cRefineryMission::Deactivate (0x82456DA8) calls it for one spawn point and has
//    the same lookup expanded in its loop over the critical props.
#ifndef UI_HUD_COMPONENTS_ENVMARKERS_H
#define UI_HUD_COMPONENTS_ENVMARKERS_H

#include "cd2/layout.h"

namespace Activity { class cSpawnPointBase; }
namespace GameManagement { class cTagGameMode; }

namespace UI
{
    namespace HUD
    {
        namespace EnvMarkers
        {
            // RuffKing's enum.
            enum eEnvMarkerType
            {
                EMT_Explosive = 0,
                EMT_Mission,
                EMT_GangMarkers,
                EMT_Helicopter,
                EMT_BleedOut,
                EMT_TacLoc,
                EMT_AU,
                EMT_AUPad,
                EMT_Beacon,
                EMT_POI,
                EMT_Damage,
                EMT_RTagOrb,
                EMT_NUM,
            };

            // STAND-IN: RuffKing's class; only the flag RemoveMarker sets is placed.
            class cGeneralMarker
            {
            public:
                // Name after RuffKing's field.
                void MarkForDeletion() { m_bMarkedForDeletion = true; }

            private:
                unsigned char m_unmodelled0[0x3D];
                bool m_bMarkedForDeletion;                      // 0x3D
                CD2_LAYOUT_CHECKS(cGeneralMarker, CD2_OFFSET(cGeneralMarker, m_bMarkedForDeletion, 0x3D))
            };

            // RuffKing's class of static functions.
            class MarkerLists
            {
            public:
                // CD2 0x82369320.
                static cGeneralMarker *FindMarker(eEnvMarkerType eType, void *pItem);
                // Out of line in RuffKing; CD2 expands it (cTagGameMode::OnEndGame, 0x82853278).
                static bool RemoveMarker(eEnvMarkerType eType, void *pItem)
                {
                    cGeneralMarker *pMarker = FindMarker(eType, pItem);
                    if (pMarker)
                    {
                        pMarker->MarkForDeletion();
                        return true;
                    }
                    return false;
                }
            };

            // RuffKing's names. CD2 0x828DB7A8 adds the marker; the removal is expanded in cTagGameMode::OnEndGame.
            bool AddRTagOrbMarker(GameManagement::cTagGameMode *pMode);
            inline bool RemoveRTagOrbMarker(GameManagement::cTagGameMode *pMode)
            {
                return MarkerLists::RemoveMarker(EMT_RTagOrb, pMode);
            }
            bool AddMissionMarker(Activity::cSpawnPointBase *pSpawnPoint);
            // CD2 has a copy, 0x82227C78, and expands it in cMission::Deactivate's loop (0x82459618).
            inline bool RemoveMissionMarker(Activity::cSpawnPointBase *pSpawnPoint)
            {
                return MarkerLists::RemoveMarker(EMT_Mission, pSpawnPoint);
            }
        }
    }
}

#endif
