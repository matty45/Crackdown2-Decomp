// GameManagement::etGameModeType. The enumerators from eGM_Campaign to eGM_CHorde are RuffKing's, with its values; CD2
// uses the same ones: each prototype class returns its own from its primary slot 14 (cGameModePrototype::RetType). The
// later ones are CD2's own modes, named after the prototype classes that return them. eGM_TimeTrial has no class in CD2.
// eGM_Max is the number of start-zone lists the manager's constructor (0x8283ED08) builds.
#ifndef GAMEMANAGEMENT_GAME_TYPES_H
#define GAMEMANAGEMENT_GAME_TYPES_H

namespace GameManagement
{
    enum etGameModeType
    {
        eGM_Invalid = -1,
        eGM_Campaign = 0,
        eGM_DeathMatch,
        eGM_TeamDeathMatch,
        eGM_Tag,
        eGM_RooftopRace,
        eGM_RoadRace,
        eGM_TimeTrial,
        eGM_Training,
        eGM_CHorde,
        eGM_KeysToTheCity,
        eGM_VehicleTag,
        eGM_ATVAssault,
        eGM_TeamATVAssault,
        eGM_Renegades,
        eGM_HunterGatherer,
        eGM_TeamHunterGatherer,
        eGM_Max,
    };
}

#endif
