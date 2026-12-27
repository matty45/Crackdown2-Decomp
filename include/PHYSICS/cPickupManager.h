// PHYSICS::PICKUP::cPickupManager (Crackdown 2). Names, members and their order from RuffKing (Physics/cPickupManager.h);
// CD2's constructor (0x8270B448), its table 0x82139938 and the functions in src/PHYSICS/cPickupManager.cpp give the
// offsets. CD2 allocates 0x3754 bytes (0x8270B320); the pointer to the one manager is at 0x83800E20.
#ifndef PHYSICS_CPICKUPMANAGER_H
#define PHYSICS_CPICKUPMANAGER_H

#include "GDb/cDebugPageHandler.h"
#include "PHYSICS/cDynamicPickup.h"
#include "PHYSICS/cPickupBase.h"
#include "SaveGame/cLoadSaveObject.h"
#include "cd2/layout.h"
#include "fun_runtime/qlist.h"
#include "rws/eventhandler.h"

struct SBitStream;

namespace PHYSICS
{
    class cOBBox;

    namespace PICKUP
    {
        struct SimpleSpacialGrid
        {
            cPickupBase *PickupsInZone;
        };

        class cPickupManager : public RWS::CEventHandler, public SaveGame::cLoadSaveObject,
                               public GDb::cDebugPageHandler
        {
        public:
            typedef Fun_Runtime::cQNode<cDynamicPickup> tDynamicPickupNode;

            cPickupManager();
            virtual ~cPickupManager();
            virtual void HandleEvents(RWS::CMsg &Msg);              // 5: 0x8270B708
            virtual void Load(SaveGame::cLoadStream *pStream);      // 0x8226B2F0
            virtual void Save(SaveGame::cSaveStream *pStream);      // 0x822708A8

            int RegisterPickup(cPickupBase *pPickup);
            // RuffKing has it out of line; CD2 expands it in cTagGameMode::RespawnOrb (0x82852AC0).
            void ReRegisterPickup(cPickupBase *pPickup, const Fun_Runtime::Vec3 &NewPos)
            {
                RemovePickupFromGrid(pPickup);
                pPickup->SetPosition(NewPos);
                AddPickupToGrid(pPickup);
            }
            // RuffKing's takes a second argument that CD2's code (0x8270BB10) does not read.
            cPickupBase *CheckForCollision(cOBBox *pBox);
            cPickupBase *CheckForCollision(Fun_Runtime::Vec3 *pPosition);
            void AddHiddenPickup(eArea kPickupArea);
            void AddAgilityPickup(eArea kPickupArea);

            tDynamicPickupNode *AddDynamicPickupToWorld(const Fun_Runtime::Vec3 &Pos, int nType);
            void RemoveDynamicPickupFromWorld(tDynamicPickupNode *pNode);
            cDynamicPickup *ProcessDynamicPickupInitMsg(unsigned int nObjectID, unsigned int nSentNodeID,
                                                        const Fun_Runtime::Vec3 &vPosition, unsigned int nTimeStamp);
            void ProcessDynamicPickupTermMsg(unsigned int nObjectID, unsigned int nSentNodeID);
            void NetSendPickupAcknowledgement(unsigned int ePickupType, unsigned int nPickupID, unsigned int nPlayerID,
                                              bool bAllowPickup);
            void NetReceivePickupRequest(SBitStream &BitStream);
            void NetReceivePickupAcknowledgement(SBitStream &BitStream);
            static unsigned int GetNetPickupID(int nType, int nIndex);
            static unsigned int GetTypeFromPickupID(int nPickupID);
            static unsigned int GetIndexFromPickupID(int nPickupID);
            tDynamicPickupNode *AddNetAuthDynamicPickup(const Fun_Runtime::Vec3 &Pos, int nType, unsigned char nHostID,
                                                        unsigned int nIndex);
            void RemoveNetAuthDynamicPickup(tDynamicPickupNode *pNode);

            void DrawClosePickups();
            void DrawCoordContents(int X, int Y);
            void AddPickupToGrid(cPickupBase *pPickup);
            void RemovePickupFromGrid(cPickupBase *pPickup);
            static void GetGridSpaceFromWorldCoords(const Fun_Runtime::Vec3 *pWorldPos, int *X, int *Y);

            static bool s_bEnablePickups;                           // 0x83099BBC

        protected:
            enum { NUM_PICKUPS = 1000, SIMPLE_GRID_RES = 50, NUM_DYNAMIC_PICKUPS = 100 };

            static cDynamicPickup *FindDynamicPickupInHash(unsigned int nObjectID);
            void UpdateDynamicPickups();

            cPickupBase *m_pPickups[NUM_PICKUPS];                   // 0xC
            int m_NextPickupID;                                     // 0xFAC
            unsigned int m_NumHiddenPickups;                        // 0xFB0
            unsigned int m_NumAgilityPickups;                       // 0xFB4
            unsigned int m_NumOnlineOrbPickups;                     // 0xFB8
            unsigned int m_NumCollectedHiddenPickups;               // 0xFBC
            unsigned int m_NumCollectedAgilityPickups;              // 0xFC0
            unsigned int m_NumCollectedOnlineOrbPickups;            // 0xFC4
            unsigned int m_NumHiddenPickupsInArea[eArea_Num];       // 0xFC8
            unsigned int m_NumAgilityPickupsInArea[eArea_Num];      // 0xFD8
            unsigned int m_NumOnlineOrbPickupsInArea[eArea_Num];    // 0xFE8
            unsigned int m_NumCollectedHiddenPickupsInArea[eArea_Num];      // 0xFF8
            unsigned int m_NumCollectedAgilityPickupsInArea[eArea_Num];     // 0x1008
            unsigned int m_NumCollectedOnlineOrbPickupsInArea[eArea_Num];   // 0x1018
            int m_LastHiddenPickupsTime;                            // 0x1028
            int m_LastAgilityPickupsTime;                           // 0x102C
            SimpleSpacialGrid m_pSimpleSpacialGrid[SIMPLE_GRID_RES][SIMPLE_GRID_RES];   // 0x1030
            Fun_Runtime::cQList<cDynamicPickup, NUM_DYNAMIC_PICKUPS, 0> m_DynamicPickupPool; // 0x3740

            CD2_LAYOUT_CHECKS(cPickupManager,
                CD2_SIZE(cPickupManager, 0x3754)
                CD2_OFFSET(cPickupManager, m_pPickups, 0xC)
                CD2_OFFSET(cPickupManager, m_NextPickupID, 0xFAC)
                CD2_OFFSET(cPickupManager, m_LastHiddenPickupsTime, 0x1028)
                CD2_OFFSET(cPickupManager, m_pSimpleSpacialGrid, 0x1030)
                CD2_OFFSET(cPickupManager, m_DynamicPickupPool, 0x3740))
        };
        extern cPickupManager *g_pPickupManager;

        void InitialisePickupManager();                             // CD2 0x8270B320
        void TerminatePickupManager();                              // CD2 0x8270B3C8
    }
}

#endif // PHYSICS_CPICKUPMANAGER_H
