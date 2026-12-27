// GameManagement::cGameMode (Crackdown 2): STAND-IN. Members, functions and signatures from RuffKing and Burn
// (GameManagement/cGameMode.h). CD2's table 0x8215AFA8 (stored by the destructor, 0x8283BB28) has 72 slots. The names
// follow Burn's order; CD2 has slots that neither build has (vfN: the slot index), and these place the rest: slot 8 tests
// the local player's entry in the session, 24 and 25 are the two that cPvPGameMode (0x8215B3B0) overrides with "true" and
// its prototype's damage profile, 30 returns true, 31 and 32 are called by cGameModeManager's functions of the same names,
// 38 to 40 call cPvPGameMode's versions, 61 to 64 are cTagGameMode's HUD and pickup overrides, and cDynamicPickup::
// ReplicateFieldsRead (0x8270B138) calls 64 with the pickup's node and its previous state.
#ifndef GAMEMANAGEMENT_CGAMEMODE_H
#define GAMEMANAGEMENT_CGAMEMODE_H

#include "GameManagement/cGameModePrototype.h"
#include "fun_runtime/vector.h"
#include "network/netrole.h"
#include "cd2/layout.h"

class cReplicatedClass;
struct NETWORK_SEND_QUEUE_OPTIONS;

namespace Fun_Runtime
{
    class Mtx;
    class Vec3;
    template <class T> class cQNode;
}
namespace CHARACTER
{
    class cCharacter;
    class cGameDamageProfile;
}
namespace Damage { class cDamage; }
namespace Equip { class cEquipment; }
namespace GOM { class cObjectPrototype; }
namespace PHYSICS { class cDynamicPickup; }
namespace PLAYER { class cPlayer; }

namespace GameManagement
{
    class cGameModeCheckpoint;
    class cGameModeParticipant;
    class cGameModeSession;
    class cGameModeSpawnPoint;

    class cGameMode : public Network::cNetRoleObject
    {
    public:
        // CD2 expands it in the prototypes' CreateGameMode (0x828520F0).
        cGameMode(cGameModePrototype *pPrototype, cGameModeSession *pGameModeSession)
            : m_pPrototype(pPrototype), m_pGameModeSession(pGameModeSession), m_pReplicationHost(0),
              m_nReplicationBaseField(0)
        {
        }
        virtual ~cGameMode(); // 0: 0x8283BB28

    protected:
        virtual void OnLocalParticipantDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                            const Damage::cDamage &Damage); // 6: 0x8283BB98
        virtual void OnRemoteParticipantDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                             const Damage::cDamage &Damage); // 7: 0x8283BC40
        virtual bool IsLocalPlayerParticipating() const; // 8: 0x8283C600

    public:
        virtual bool SortParticipants(cGameModeParticipant *pA, cGameModeParticipant *pB); // 9: 0x8283BC48
        virtual bool vf10(); // 10: returns 0
        virtual void TickUpdate(float dT); // 11: 0x823AA6F0
        virtual void OnHostDisconnected(unsigned char nHostID); // 12: empty
        virtual void MigrateHost(unsigned char nHostID, unsigned char nOldHost); // 13: 0x8283C650
        virtual void ReplicateInitialFields(); // 14: empty
        virtual void ReplicateFieldsWrite(); // 15: empty
        virtual void ReplicateFieldsRead(); // 16: empty
        virtual unsigned int GetMaxReplicatedFields() const; // 17: returns 0
        virtual bool IsTeamScorePersistent() const; // 18: returns 0
        virtual int RetTeamScore(unsigned int nTeamID) const; // 19: returns 0
        virtual bool vf20(); // 20: 0x8283B2A0
        virtual bool vf21(); // 21: 0x8283C818
        virtual cGameModeSpawnPoint *GetPlayerSpawnPoint(Fun_Runtime::Mtx &mXForm, PLAYER::cPlayer *pPlayer) const; // 22
        virtual void OnLocalPlayerRespawning(PLAYER::cPlayer *pPlayer); // 23: 0x8283C7E0
        virtual bool IsBlockingSpawnPoints() const; // 24: returns 0
        virtual const CHARACTER::cGameDamageProfile *RetDamageProfile() const; // 25: returns 0
        virtual void OnPlayerLeave(CHARACTER::cCharacter *pCharacter, cGameModeParticipant *pParticipant); // 26: 0x8283BE48
        virtual void OnPlayerJoin(CHARACTER::cCharacter *pCharacter, cGameModeParticipant *pParticipant); // 27: 0x8283BEC0
        virtual void OnPickupDropped(const Fun_Runtime::Vec3 &vPos, bool bLocalPlayer); // 28: empty
        virtual void OnPickupRequestDenied(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter); // 29: empty
        virtual bool CanParticipantCollectPickup(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter,
                                                 bool bLocalPlayer) const; // 30: returns 1
        virtual void OnPickupCollected(PHYSICS::cDynamicPickup *pPickup, CHARACTER::cCharacter *pCharacter,
                                       bool bLocalPlayer); // 31: 0x8283CD70
        virtual void OnPlayerDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                  const Damage::cDamage &Damage); // 32: 0x823AF048
        virtual void OnSatchelChargeAttached(CHARACTER::cCharacter *pThrower, CHARACTER::cCharacter *pVictim); // 33
        virtual void vf34(); // 34: empty
        virtual void vf35(); // 35: empty
        virtual void vf36(); // 36: empty
        virtual void vf37(); // 37: empty
        virtual void OnBeginGame(); // 38: 0x8283BF50
        virtual void OnEndGame(); // 39: 0x8283C2C0
        virtual void OnEndPostGame(); // 40: empty
        virtual void OnParticipantEnteredCheckpoint(cGameModeParticipant *pParticipant,
                                                    cGameModeCheckpoint *pCheckpoint); // 41: empty
        virtual void OnParticipantLeftCheckpoint(cGameModeParticipant *pParticipant,
                                                 cGameModeCheckpoint *pCheckpoint); // 42: empty
        virtual bool AreEnemies(PLAYER::cPlayer *pPlayerA, PLAYER::cPlayer *pPlayerB) const; // 43: 0x8283D368
        virtual void SetEndLimit(unsigned int nEndLimit); // 44: empty
        virtual void vf45(); // 45 to 51: empty; RuffKing has two events for the local player's kills here
        virtual void vf46();
        virtual void vf47();
        virtual void vf48();
        virtual void vf49();
        virtual void vf50();
        virtual void vf51();
        virtual bool CanRenderHUD() const; // 52: returns 1
        virtual bool CanRenderScores() const; // 53: returns 1
        virtual void OverridePlayerSpawnPoint(cGameModeSpawnPoint *pSpawnPoint); // 54: empty
        virtual cGameModeSpawnPoint *GetPlayerSpawnPointOverride(); // 55: returns 0
        virtual void vf56(); // 56: 0x8283D468
        virtual void *vf57(); // 57: returns 0
        virtual void *vf58(); // 58: returns 0
        virtual float RetVehicleFadeDelay(); // 59: 0x8283C970
        virtual float vf60(); // 60: 0x8283C980, returns 200
        virtual void RenderHUD(float &nX, float &nY); // 61: empty
        virtual void AttachSimulatedPickup(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned int nTypeID,
                                           unsigned int nIndex); // 62: 0x8283CB00
        virtual void DetachSimulatedPickup(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned int nTypeID,
                                           unsigned int nIndex); // 63: 0x8283CBA8
        virtual void OnPickupStateChanged(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned char nOldState); // 64
        virtual void AttachSimulatedWeaponPickup(Equip::cEquipment *pEquipment, unsigned int nIndex); // 65: 0x8283CD20
        virtual void DetachSimulatedWeaponPickup(Equip::cEquipment *pEquipment, unsigned int nIndex); // 66: empty
        virtual void BroadcastVoiceData(unsigned char *pData, unsigned int dataSize,
                                        const NETWORK_SEND_QUEUE_OPTIONS *pNetworkSendQueueOptions,
                                        unsigned int flags); // 67: 0x8283D480
        virtual bool VehicleEjectAllowedOnBadTOICount(); // 68: returns 1
        virtual bool vf69(int nNode, void *pObject); // 69: 0x8283D560
        virtual bool vf70() const; // 70: returns 0
        virtual bool vf71() const; // 71: returns 0

        // RuffKing's names. CD2 expands RetType in cNonGameBase::Persist (0x82653E88): the prototype's virtual slot 14.
        etGameModeType RetType() const { return m_pPrototype->RetType(); }
        cGameModePrototype *RetPrototype() const { return m_pPrototype; }
        cGameModeSession *RetGameModeSession() const { return m_pGameModeSession; }
        // RuffKing's name: CD2 0x8283BCB8, which cGameModeManager::AddDefaultEquipment (0x828408E0) calls.
        void AddDefaultEquipment(CHARACTER::cCharacter *pCharacter);

    protected:
        typedef Fun_Runtime::cVector<GOM::cObjectPrototype *> tEquipmentStore;

        void RemoveLocalPlayerEquipment();

        cGameModePrototype *m_pPrototype;                       // 0x8
        cGameModeSession *m_pGameModeSession;                   // 0xC
        tEquipmentStore m_vLocalPlayerEquipmentStore;           // 0x10
        cReplicatedClass *m_pReplicationHost;                   // 0x20
        unsigned int m_nReplicationBaseField;                   // 0x24

        CD2_LAYOUT_CHECKS(cGameMode,
            CD2_SIZE(cGameMode, 0x28)
            CD2_OFFSET(cGameMode, m_pPrototype, 0x8)
            CD2_OFFSET(cGameMode, m_vLocalPlayerEquipmentStore, 0x10)
            CD2_OFFSET(cGameMode, m_pReplicationHost, 0x20))
    };
}

#endif // GAMEMANAGEMENT_CGAMEMODE_H
