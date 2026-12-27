// GameManagement::cTagGameMode (Crackdown 2). Class, members and signatures from RuffKing's cTagGameMode.h; CD2's table
// is 0x8215C658 and its functions are in src/GameManagement/cTagGameModePrototype.cpp's range, as in RuffKing's
// cTagGameMode.cpp.
#ifndef GAMEMANAGEMENT_CTAGGAMEMODE_H
#define GAMEMANAGEMENT_CTAGGAMEMODE_H

#include <list>
#include "GameManagement/cPvPGameMode.h"
#include "GameManagement/cTagGameModePrototype.h"
#include "fun_runtime/allocator.h"
#include "fun_runtime/vec3.h"

namespace GameManagement
{
    class cTagParticipant;

    class cTagGameMode : public cPvPGameMode
    {
    public:
        // CD2 expands it in cTagGameModePrototype::CreateGameMode (0x828520F0).
        cTagGameMode(cGameModePrototype *pPrototype, cGameModeSession *pGameModeSession)
            : cPvPGameMode(pPrototype, pGameModeSession), m_OrbID(0), m_fOrbRespawnTimer(0.0f),
              m_vMigrationDropPosition(0.0f, 0.0f, 0.0f), m_nMigrationLastCarrierID(0xFF)
        {
        }
        virtual ~cTagGameMode();
        cTagGameModePrototype *RetTagPrototype() const { return static_cast<cTagGameModePrototype *>(m_pPrototype); }
        virtual void TickUpdate(float dT); // 11: 0x82852A10
        virtual void OnBeginGame(); // 38: 0x82853190
        virtual void OnEndGame(); // 39: 0x82853278
        virtual void OnHostDisconnected(unsigned char nHostID); // 12: 0x8286F5E8
        virtual void MigrateHost(unsigned char nHostID, unsigned char nOldHost); // 13: 0x82853310
        virtual bool CanParticipantCollectPickup(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter,
                                                 bool bLocalPlayer) const; // 30: 0x82852C90
        virtual void OnPickupCollected(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter,
                                       bool bLocalPlayer); // 31: 0x82852CD0
        virtual void OnPickupDropped(const Fun_Runtime::Vec3 &vPos, bool bLocalPlayer); // 28: 0x82852DA0
        virtual void OnPlayerLeave(CHARACTER::cCharacter *pCharacter, cGameModeParticipant *pParticipant); // 26: 0x82853140
        virtual void OnPlayerDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                  const Damage::cDamage &Damage); // 32: 0x82852E18
        void RemoveOrbCarrier(cTagParticipant *pTagParticipant, PLAYER::cPlayer *pPlayer);
        virtual void AttachSimulatedPickup(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned int nTypeID,
                                           unsigned int nIndex); // 62: 0x82853678
        virtual void DetachSimulatedPickup(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned int nTypeID,
                                           unsigned int nIndex); // 63: 0x828536A8
        virtual void OnPickupStateChanged(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned char nOldState); // 64
        Fun_Runtime::Vec3 RetOrbPosition() const;
        virtual void RenderHUD(float &nX, float &nY); // 61: 0x82853730
        virtual cGameModeSpawnPoint *GetPlayerSpawnPoint(Fun_Runtime::Mtx &mXForm, PLAYER::cPlayer *pPlayer) const; // 22

    protected:
        typedef std::list<unsigned char, Fun_Runtime::cAllocator<unsigned char> > tOrbCarrierID;

        void CreateOrb(const Fun_Runtime::Vec3 &vPos);
        void RespawnOrb();
        void DeleteOrb();
        void ForceDropOrb(CHARACTER::cCharacter *pCharacter);

        Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *m_OrbID;  // 0x28
        float m_fOrbRespawnTimer;                               // 0x2C
        tOrbCarrierID m_lOrbCarriers;                           // 0x30
        Fun_Runtime::Vec3 m_vMigrationDropPosition;             // 0x40
        unsigned char m_nMigrationLastCarrierID;                // 0x50

        CD2_LAYOUT_CHECKS(cTagGameMode,
            CD2_SIZE(cTagGameMode, 0x60)
            CD2_OFFSET(cTagGameMode, m_OrbID, 0x28)
            CD2_OFFSET(cTagGameMode, m_lOrbCarriers, 0x30)
            CD2_OFFSET(cTagGameMode, m_vMigrationDropPosition, 0x40)
            CD2_OFFSET(cTagGameMode, m_nMigrationLastCarrierID, 0x50))
    };
}

#endif
