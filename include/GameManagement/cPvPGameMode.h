// GameManagement::cPvPGameMode (Crackdown 2): STAND-IN. RuffKing's cPvPGameMode.h; CD2's table is 0x8215B3B0. Its
// functions lie in 0x8283E848-0x8283ED08, beside its prototype's.
#ifndef GAMEMANAGEMENT_CPVPGAMEMODE_H
#define GAMEMANAGEMENT_CPVPGAMEMODE_H

#include "GameManagement/cGameMode.h"
#include "CHARACTER/cCharacter.h"
#include "PLAYER/cPlayer.h"

namespace GameManagement
{
    // Out of line in RuffKing (cGameMode.cpp); CD2 expands it in the modes that take the local player's equipment
    // (cTagGameMode::RemoveOrbCarrier, 0x82852958). Here rather than in cGameMode.h, whose other users need neither class.
    inline void cGameMode::RemoveLocalPlayerEquipment()
    {
        PLAYER::RetLocalPlayerCharacter()->RetActionManager().DropCarriedAllEquipmentImmediately(true);
    }

    class cPvPGameMode : public cGameMode
    {
    public:
        cPvPGameMode(cGameModePrototype *pPrototype, cGameModeSession *pGameModeSession)
            : cGameMode(pPrototype, pGameModeSession)
        {
        }
        // Out of line in RuffKing. CD2's derived destructors (0x828528C0) store this class's table and call
        // ~cGameMode, and the copy in the deleting destructor (0x8284FF20) lies with the first object that uses it.
        virtual ~cPvPGameMode() {}
        virtual const CHARACTER::cGameDamageProfile *RetDamageProfile() const; // 25: 0x8283E848
        virtual void OnBeginGame(); // 38: 0x8283E858
        virtual void OnEndGame(); // 39: 0x8283E928
        virtual void OnEndPostGame(); // 40: 0x8283E9E0
        virtual bool IsBlockingSpawnPoints() const { return true; } // 24: 0x8288FB78

    protected:
        virtual void OnLocalParticipantDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                            const Damage::cDamage &Damage); // 6: 0x8283EC30
        virtual void OnRemoteParticipantDied(CHARACTER::cCharacter *pKiller, CHARACTER::cCharacter *pVictim,
                                             const Damage::cDamage &Damage); // 7: 0x8283EC98

        CD2_LAYOUT_CHECKS(cPvPGameMode, CD2_SIZE(cPvPGameMode, 0x28))
    };
}

#endif // GAMEMANAGEMENT_CPVPGAMEMODE_H
