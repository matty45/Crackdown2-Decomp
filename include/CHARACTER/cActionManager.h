// STAND-IN: reference class has no bases. CD2 constructor 0x82543408 constructs this member at character +0x1530
// and the following animation interface at +0x1B30, fixing size 0x600. Its reference-named state record starts
// at +0x150; the inventory is therefore character +0x1770. Other own fields remain opaque.
#ifndef CHARACTER_CACTIONMANAGER_H
#define CHARACTER_CACTIONMANAGER_H

#include "CHARACTER/cActionManagerCharacterStateInfo.h"
namespace Prop { class cTurretBase; }
namespace CHARACTER
{
    class cActionManager
    {
    public:
        ~cActionManager();
        bool ForceOutOfVehicle(); // CD2 0x8257B850
        // RuffKing's names; cCharacterInterface's slots 102/103 (0x8254F170/0x8254F190) forward to them.
        bool ForceRappel(); // CD2 0x8257B908
        bool ForceOntoTurret(Prop::cTurretBase *pTurret); // CD2 0x8257B9E8
        cActionManagerCharacterStateInfo &RetCharacterStateInfo() { return m_CharacterStateInfo; }
        const cActionManagerCharacterStateInfo &RetCharacterStateInfo() const { return m_CharacterStateInfo; }
        // CD2 0x82464F08 clears bit 0x80 of this byte on the local player's character; the bytes show the store
        // through an inlined cActionManager method (the caller keeps the dead `addi rX, this, 0x1530`). Name ours.
        void ClearMissionFlag() { m_nFlags5F0 &= ~0x80; }
    private:
        unsigned char m_unmodelled0[0x150];
        cActionManagerCharacterStateInfo m_CharacterStateInfo;
        unsigned char m_unmodelled5D0[0x5F0 - 0x5D0];
        // CD2 0x82464F08 (cBeaconMission::Deactivate) clears this byte's high bit on the local player's character.
        // The name is ours; the action manager's own field order past the state record is not recovered.
        unsigned char m_nFlags5F0;
        unsigned char m_unmodelled5F1[0x600 - 0x5F1];
        CD2_LAYOUT_CHECKS(cActionManager,
            CD2_SIZE(cActionManager, 0x600)
            CD2_OFFSET(cActionManager, m_CharacterStateInfo, 0x150))
    };
}
#endif
