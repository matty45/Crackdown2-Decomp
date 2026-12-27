// UI::Map (Crackdown 2): STAND-IN for the marker switches and the marker lists. Names from RuffKing (UI/Map:
// SetMarkersVisible 0x82A6FFF8, m_bMarkersVisible, eMarkerType). CD2's flags are at 0x837C2F84: cTagGameMode::OnBeginGame
// (0x82853190) sets entries 11 and 29, RuffKing's pickup and launch pad types.
#ifndef UI_MAP_H
#define UI_MAP_H

namespace Activity { class cSpawnPointBase; }
namespace AI { class cAiPlayer; }
namespace PHYSICS { class cDynamicPickup; }
namespace UI
{
    namespace Map
    {
        enum eMarkerType
        {
            eMarkerType_Player = 0,
            eMarkerType_ProxyPlayer,
            eMarkerType_SupplyPoint,
            eMarkerType_Beacon,
            eMarkerType_AbsorptionUnit,
            eMarkerType_Junction,
            eMarkerType_TacticalLocation,
            eMarkerType_Breach,
            eMarkerType_Mission,
            eMarkerType_Zone,
            eMarkerType_Equipment,
            eMarkerType_Pickup,
            eMarkerType_Vehicle,
            eMarkerType_Race,
            eMarkerType_RaceStart,
            eMarkerType_VehicleStunt,
            eMarkerType_WingsuitStunt,
            eMarkerType_CaptureZone,
            eMarkerType_AgilityOrb,
            eMarkerType_HiddenOrb,
            eMarkerType_ActiveRenegadeOrb,
            eMarkerType_AgilityRenegadeOrb,
            eMarkerType_DrivingRenegadeOrb,
            eMarkerType_OnlineOrb,
            eMarkerType_Ai,
            eMarkerType_Turret,
            eMarkerType_LandingZone,
            eMarkerType_PointOfInterest,
            eMarkerType_Death,
            eMarkerType_LaunchPad,
            eMarkerType_BeaconAULink,
            eMarkerType_BeaconTowerLink,
            eMarkerType_RaceCheckPointLink,
            eMarkerType_Direction,
            eMarkerType_HUDMessage,
            // CD2 has six types more (0x83A01CBC holds 41 lists of 0x2C bytes before 0x83A023C8); the names are ours, from
            // the class that registers itself: cHWProjectile (0x8262AE08), cProxMine (0x82620F40), a capture object of
            // the horde mode (0x8287EFE0), the Renegades convoy (0x82873948) and its checkpoints (0x82875C00), and
            // cHordeBeam (0x82867E48).
            eMarkerType_HWProjectile,
            eMarkerType_ProxMine,
            eMarkerType_HordeObject,
            eMarkerType_RenegadesConvoy,
            eMarkerType_RenegadesCheckpoint,
            eMarkerType_HordeBeam,
            eMarkerType_Num,
        };

        extern bool m_bMarkersVisible[eMarkerType_Num];

        // Out of line in RuffKing; CD2 expands it.
        inline void SetMarkersVisible(eMarkerType kType, bool isVisible)
        {
            m_bMarkersVisible[kType] = isVisible;
        }

        // RuffKing's base of the markers (CD2's derived constructors store their object at 0x278). Only the size is
        // modelled.
        class Marker
        {
        protected:
            unsigned char m_unmodelled0[0x278];
        };
        // CD2 0x828891A0 (0x280 bytes) and 0x823617F8 (0x27C bytes).
        class AiMarker : public Marker
        {
        public:
            explicit AiMarker(AI::cAiPlayer *pNPC);

        private:
            bool m_bPing;                       // 0x278
            AI::cAiPlayer *m_pNPC;              // 0x27C
        };
        class PickupMarker : public Marker
        {
        public:
            explicit PickupMarker(PHYSICS::cDynamicPickup *pPickup);

        private:
            PHYSICS::cDynamicPickup *m_pPickup; // 0x278
        };

        // RuffKing's names. CD2 0x82223708 returns whether the type's list (0x83A023C8) has a marker of the object;
        // 0x82887CB8 adds a marker to the type's two lists (0x83A01CBC, 0x83A023C8); 0x82887D38 takes the object's marker
        // out of both, destroys it and returns whether there was one. A vehicle marker is found by a pointed-to object ID
        // (cAgencySquadChopper::TermForReuse, 0x826F28F0), the others by the object's address.
        bool VerifyObject(eMarkerType kMarkerType, void *pObject);
        void AddMarker(eMarkerType kMarkerType, Marker *pMarker);
        bool RemoveMarker(eMarkerType kMarkerType, void *pObject);

        // CD2 0x8288FCA0, which cCityGliderMission::Activate and cRefineryMission::OnEnterGlobalMissionState call too.
        bool AddMissionMarker(Activity::cSpawnPointBase *pSpawnPoint);

        // Out of line in RuffKing (whose AI marker takes a character); CD2 expands them in cAiPlayer's constructor
        // (0x823E8650) and in the pickup manager (0x8270C1D0, 0x8270C2C8).
        inline bool AddAiMarker(AI::cAiPlayer *pNPC)
        {
            if (VerifyObject(eMarkerType_Ai, pNPC))
                return false;
            AddMarker(eMarkerType_Ai, new AiMarker(pNPC));
            return true;
        }
        inline bool AddPickupMarker(PHYSICS::cDynamicPickup *pPickup)
        {
            if (VerifyObject(eMarkerType_Pickup, pPickup))
                return false;
            AddMarker(eMarkerType_Pickup, new PickupMarker(pPickup));
            return true;
        }
        inline bool RemovePickupMarker(PHYSICS::cDynamicPickup *pPickup)
        {
            return RemoveMarker(eMarkerType_Pickup, pPickup);
        }
    }
}

#endif
