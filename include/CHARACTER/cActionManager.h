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
        // RuffKing's name; CD2 0x8257C0A0.
        void DropCarriedAllEquipmentImmediately(bool bDelete);
        // RuffKing's names; cCharacterInterface's slots 102/103 (0x8254F170/0x8254F190) forward to them.
        bool ForceRappel(); // CD2 0x8257B908
        bool ForceOntoTurret(Prop::cTurretBase *pTurret); // CD2 0x8257B9E8
        bool IsAimingTurret() const; // RuffKing's name; CD2 0x822FAA08
        cActionManagerCharacterStateInfo &RetCharacterStateInfo() { return m_CharacterStateInfo; }
        const cActionManagerCharacterStateInfo &RetCharacterStateInfo() const { return m_CharacterStateInfo; }
        // RuffKing's (out of line there); CD2 expands both in cSucknBlowGun (0x82638048), which tests the inventory's
        // pointers at +0x370 and +0x350.
        Equip::cEquipment *RetEquipmentCurrentTurret() { return m_CharacterStateInfo.RetInventory().RetTurret(); }
        Equip::cEquipment *RetEquipmentCurrentPrimary()
        {
            if (RetEquipmentCurrentTurret() != 0)
                return RetEquipmentCurrentTurret();
            return m_CharacterStateInfo.RetInventory().RetPrimary();
        }
        // RuffKing's (out of line there); CD2 expands it in cPlayerTargeting::DoTargetingTrace (0x827796B8).
        cGameBase *RetInteractionProp() { return m_CharacterStateInfo.RetInteractionProp(); }
        // CD2 0x82464F08 clears bit 0x80 of this byte on the local player's character; the bytes show the store
        // through an inlined cActionManager method (the caller keeps the dead `addi rX, this, 0x1530`). Name ours.
        void ClearMissionFlag() { m_nFlags5F0 &= ~0x80; }
        // CD2's two channel-apply bodies (expanded at 0x823F2D50 / 0x823F3080).
        void ApplyFullBodyParams(const Anim::cAnimationParams &params)
        {
            m_CharacterStateInfo.m_MainGenericParams = params;
            m_nFlags5EF = (m_nFlags5EF & 0xAF) | 0x40;
        }
        void ApplyUpperBodyParams(const Anim::cAnimationParams &params)
        {
            m_CharacterStateInfo.m_UpperGenericParams = params;
            m_nFlags5EF = (m_nFlags5EF & ~0x0C) | 0x08;
        }
        unsigned char m_unmodelled0[0x150];
        cActionManagerCharacterStateInfo m_CharacterStateInfo;
        unsigned char m_unmodelled5D0[0x5E0 - 0x5D0];
        // CD2's HandleTryToExitInteractPermisiionQuery (0x826DE498/0x826BDDD8) tests bit 0x8 of the character's byte
        // at +0x1B10; the name is ours.
        unsigned char m_nFlags5E0;              // 0x5E0
        unsigned char m_unmodelled5E1[0x5E5 - 0x5E1];
        // CD2 cPlayer::IsPlayerRecentlyStunnedOrDamagedNotControllable (0x82720AD0) reads these packed flag bytes
        // through the character's action manager. Individual bit names are not recovered; storage is explicit.
        unsigned char m_nFlags5E5;              // 0x5E5
        unsigned char m_nFlags5E6;              // 0x5E6
        // cSucknBlowGun::TickUpdate (0x82635DF0) stops the gun while bit 0x80 of this byte is set. Name ours.
        unsigned char m_nFlags5E7;              // 0x5E7
        unsigned char m_nFlags5E8;              // 0x5E8
        unsigned char m_unmodelled5E9[0x5EF - 0x5E9];
        unsigned char m_nFlags5EF;              // 0x5EF: animation-channel option bits; name ours
        // CD2 0x82464F08 (cBeaconMission::Deactivate) clears this byte's high bit on the local player's character.
        // The name is ours; the action manager's own field order past the state record is not recovered.
        unsigned char m_nFlags5F0;
        unsigned char m_unmodelled5F1[0x600 - 0x5F1];
        CD2_LAYOUT_CHECKS(cActionManager,
            CD2_SIZE(cActionManager, 0x600)
            CD2_OFFSET(cActionManager, m_CharacterStateInfo, 0x150)
            CD2_OFFSET(cActionManager, m_nFlags5E5, 0x5E5)
            CD2_OFFSET(cActionManager, m_nFlags5E0, 0x5E0)
            CD2_OFFSET(cActionManager, m_nFlags5E6, 0x5E6)
            CD2_OFFSET(cActionManager, m_nFlags5E7, 0x5E7)
            CD2_OFFSET(cActionManager, m_nFlags5E8, 0x5E8)
            CD2_OFFSET(cActionManager, m_nFlags5EF, 0x5EF))
    };
}
#endif
