// UI::HUD::MissionStatusHUD (Crackdown 2): STAND-IN for the static entry point only. Name and signature from RuffKing's
// UI/HUD/Components/MissionHUD.h (base UI::Component, not modelled here). CD2's copy is 0x828E6F50:
// cTacticalObjective::ResetMission (0x82478868) passes false, the mission's name, the reset text, false and false.
#ifndef UI_HUD_COMPONENTS_MISSIONHUD_H
#define UI_HUD_COMPONENTS_MISSIONHUD_H

namespace UI
{
    namespace HUD
    {
        class MissionStatusHUD
        {
        public:
            static void ShowMissionStatusHUD(bool bWin, const wchar_t *pSubText, const wchar_t *pWinLoseText, bool bJingle,
                                             bool bQueued);
        };
    }
}

#endif
