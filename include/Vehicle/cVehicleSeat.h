// Vehicle::cVehicleSeat (Crackdown 2): STAND-IN. Name and member names from RuffKing's Vehicle/cVehicleSeat.h
// (size 0x58, m_pOccupant at 0x30, m_pInteractor at 0x40). CD2's seats are 0x5C bytes (cVehicle's seat array,
// Vehicle/cVehicle.h) and its RetNumberOfOccupants (0x826D9208) / RetSeatsInUse (0x826D9278) read the two safe
// pointers' payloads at 0x40 and 0x50, so CD2 has four more bytes before them. Only the members CD2's matched functions
// read are modelled.
#ifndef VEHICLE_CVEHICLESEAT_H
#define VEHICLE_CVEHICLESEAT_H

#include "cd2/layout.h"
#include "fun_runtime/safedeletablepointer.h"
#include "CHARACTER/cCharacter.h"
#include "CHARACTER/cCharacterInterface.h"

namespace Vehicle
{
    class cVehicle;

    // RuffKing's seat states (its PDB values).
    enum eVehicleSeatStatus
    {
        eVSS_Unoccupied = 0,
        eVSS_Occupied,
        eVSS_Transition,
        eVSS_MaxStates,
    };

    // RuffKing's seat sides; CD2 cVehicle::RetSwapSeat (0x826D6F48) branches on the seat's side at +0x10.
    enum eSeatSide
    {
        eSS_Left = 0,
        eSS_Right,
        eSS_MaxSeatSides,
    };

    class cVehicleSeat
    {
        friend class cVehicle;
    public:
        // RuffKing's; CD2 0x826DF8C0 (cVehicle's destructor calls it for each of its six seats).
        ~cVehicleSeat();
        // RuffKing's; CD2 0x826DFBE8.
        eVehicleSeatStatus RetStatus();
        // Inlined by CD2 into cVehicle's occupancy queries. RuffKing's occupant is the character; CD2 has the character's
        // interface here: IsInVehicle is called with the local cPlayer, the occupant of a player's seat IsA cPlayer
        // (0x826D94F8), and the driving agents (0x823F1538) compare the driver with cCharacter::RetAiPlayer's result.
        CHARACTER::cCharacterInterface *RetOccupant() { return m_pOccupant; }
        CHARACTER::cCharacter *RetInteractor() { return m_pInteractor; }

    protected:
        unsigned char m_unmodelled0[0x10];
        // RuffKing's m_nSeatSide; CD2 has one four-byte word more before m_pOccupant than RuffKing, which puts this at
        // +0x10 (RetSwapSeat, 0x826D6F48, loads a 32-bit value there and compares it with eSS_Left).
        eSeatSide m_nSeatSide;                                                      // 0x10
        unsigned char m_unmodelled14[0x34 - 0x14];
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacterInterface> m_pOccupant; // 0x34
        Fun_Runtime::cSafeDeletablePointer<CHARACTER::cCharacter> m_pInteractor;    // 0x44
        // RuffKing's; its offset follows from the next one's (RuffKing 0x50 and 0x54, four bytes less than CD2's).
        cVehicle *m_pVehicle;                                                       // 0x54
        bool m_bEjecting;                                                           // 0x58: RetStatus tests it

        CD2_LAYOUT_CHECKS(cVehicleSeat,
            CD2_SIZE(cVehicleSeat, 0x5C)
            CD2_OFFSET(cVehicleSeat, m_nSeatSide, 0x10)
            CD2_OFFSET(cVehicleSeat, m_pOccupant, 0x34)
            CD2_OFFSET(cVehicleSeat, m_pInteractor, 0x44)
            CD2_OFFSET(cVehicleSeat, m_bEjecting, 0x58))
    };
}

#endif // VEHICLE_CVEHICLESEAT_H
