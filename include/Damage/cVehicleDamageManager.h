// Damage::cVehicleDamageManager (Crackdown 2): STAND-IN. Name, own vtable (RuffKing's first virtual is Init) and member
// names from RuffKing's Damage/cVehicleDamageManager.h. CD2's cVehicle::ArbitrateOwnership (0x826DEF78) reads
// m_nBrakeUpState at 0xE8, RuffKing's offset; its complete size is RuffKing's 0x38C (cVehicle's at 0xD54 ends at
// m_pExplosionInstigator, 0x10E0). Its destructor is compiler-generated, as RuffKing's: cVehicle's (0x826CE0E8)
// destroys only m_DMManager. Only those members, m_pVehicle and the hinged components (RuffKing's offsets, which
// CD2's expanded BreakConstraints reads) are modelled; the virtuals' bodies are not.
#ifndef DAMAGE_CVEHICLEDAMAGEMANAGER_H
#define DAMAGE_CVEHICLEDAMAGEMANAGER_H

#include "cd2/layout.h"
#include "Damage/cDamageMorphManager.h"
#include "Damage/cHingedComponent.h"
#include "Damage/cVehicleDoor.h"

namespace Vehicle { class cVehicle; }
namespace Fun_Runtime { class cStringc; }

namespace Damage
{
    class cVehicleDamageManager
    {
    public:
        virtual void Init(Vehicle::cVehicle *pVehicle);
        // RuffKing's remaining virtuals, in its declaration order (CD2's manager table uses exactly these slots).
        virtual void NotifyCreatedPhysics();
        virtual void NotifyDestroyingPhysics();
        virtual void TickUpdate();
        virtual const Fun_Runtime::cStringc &RetPrototypeName();
        // RuffKing's (out of line there); CD2 has no copy: cVehicle::CalcHitMaterial (0x826D1748) tests the address.
        cDamageMorphManager *RetDamageMorphManager() { return &m_DMManager; }
        // RuffKing's name and signature; CD2 0x825FEAC0 scans m_apDoor for the door whose seat ID is nSeatID.
        cVehicleDoor *RetDoorBySeatID(unsigned char nSeatID);
        // RuffKing's (out of line there, 0x826B2208); CD2 has no copy: cVehicle::EnterGhostState (0x826D4990) and
        // 0x82732200 expand it, which ordinary inline does not do (the call stays).
        __forceinline void BreakConstraints()
        {
            cHingedComponent **ppEnd = m_apHingedCarComponent + m_nNumHingedComponents;
            for (cHingedComponent **ppComponent = m_apHingedCarComponent; ppComponent != ppEnd; ppComponent++)
                (*ppComponent)->BreakConstraint();
        }
    protected:
        Vehicle::cVehicle *m_pVehicle;                  // 0x4
        cDamageMorphManager m_DMManager;                // 0x8
        cHingedComponent *m_apHingedCarComponent[10];   // 0x94
    private:
        unsigned char m_unmodelledBC[0xE8 - 0xBC];
    public:
        unsigned char m_nBrakeUpState;                  // 0xE8
    private:
        unsigned char m_unmodelledE9[0x380 - 0xE9];
    protected:
        unsigned char m_nNumHingedComponents;           // 0x380
    private:
        unsigned char m_unmodelled381[0x38C - 0x381];
    public:

        CD2_LAYOUT_CHECKS(cVehicleDamageManager,
            CD2_SIZE(cVehicleDamageManager, 0x38C)
            CD2_OFFSET(cVehicleDamageManager, m_pVehicle, 4)
            CD2_OFFSET(cVehicleDamageManager, m_DMManager, 8)
            CD2_OFFSET(cVehicleDamageManager, m_apHingedCarComponent, 0x94)
            CD2_OFFSET(cVehicleDamageManager, m_nBrakeUpState, 0xE8)
            CD2_OFFSET(cVehicleDamageManager, m_nNumHingedComponents, 0x380))
    };
}

#endif // DAMAGE_CVEHICLEDAMAGEMANAGER_H
