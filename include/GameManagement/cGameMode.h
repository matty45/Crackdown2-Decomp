// GameManagement::cGameMode (Crackdown 2): STAND-IN. Name and base from Burn (GameManagement/cGameMode.h). Only the
// virtual CD2's code is seen to call is placed: cDynamicPickup::ReplicateFieldsRead (0x8270B138) calls primary slot 64
// (+0x100) with the pickup's node and its previous state, which is Burn's OnPickupStateChanged(pID, nOldState). The
// slots between cNetRoleObject's and it are not identified (vfN is the slot index). No code here installs the table.
#ifndef GAMEMANAGEMENT_CGAMEMODE_H
#define GAMEMANAGEMENT_CGAMEMODE_H

#include "network/netrole.h"
#include "cd2/layout.h"

namespace Fun_Runtime { template <class T> class cQNode; }
namespace PHYSICS { class cDynamicPickup; }
namespace GameManagement { class cGameModePrototype; }

namespace GameManagement
{
    class cGameMode : public Network::cNetRoleObject
    {
    public:
        virtual void vf6(); virtual void vf7(); virtual void vf8(); virtual void vf9(); virtual void vf10();
        virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
        virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19(); virtual void vf20();
        virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24(); virtual void vf25();
        virtual void vf26(); virtual void vf27(); virtual void vf28(); virtual void vf29(); virtual void vf30();
        virtual void vf31(); virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
        virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39(); virtual void vf40();
        virtual void vf41(); virtual void vf42(); virtual void vf43(); virtual void vf44(); virtual void vf45();
        virtual void vf46(); virtual void vf47(); virtual void vf48(); virtual void vf49(); virtual void vf50();
        virtual void vf51(); virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
        virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59(); virtual void vf60();
        virtual void vf61(); virtual void vf62(); virtual void vf63();
        virtual void OnPickupStateChanged(Fun_Runtime::cQNode<PHYSICS::cDynamicPickup> *pID, unsigned char nOldState);

        // RuffKing's cGameMode::m_pPrototype at +0x8; CD2's cTagParticipant::RetParticipantColour (0x82854720) reads
        // the session's game mode at +0x24C, this pointer at +0x8, then the prototype's orb colour at +0x1D4.
        cGameModePrototype *m_pPrototype;                       // 0x8

        CD2_LAYOUT_CHECKS(cGameMode,
            CD2_OFFSET(cGameMode, m_pPrototype, 0x8))
    };
}

#endif // GAMEMANAGEMENT_CGAMEMODE_H
