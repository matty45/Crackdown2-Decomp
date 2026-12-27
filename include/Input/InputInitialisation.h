// Input action IDs (Burn: Input/InputInitialisation.cpp defines `__int32 GA_*` globals). CD2's input initialisation
// (0x8267E7F8) registers each action by its key and display names and stores the ID: 0x8377AB20 is
// "character_objectinteract" / "Object Interact", 0x8377AB1C "character_objectdrop" / "Object Drop".
// Only the IDs used by matched code are declared.
#ifndef INPUT_INPUTINITIALISATION_H
#define INPUT_INPUTINITIALISATION_H

extern int GA_CHARACTER_OBJECTINTERACT;
extern int GA_CHARACTER_OBJECTDROP;
// 0x8377AB24 / 0x8377AB28: registered by the same initialiser (0x8267E7F8) as
// "character_activatecamcut" / "character_entervehicle"; names ours, from those strings.
extern int GA_CHARACTER_ACTIVATECAMCUT;
extern int GA_CHARACTER_ENTERVEHICLE;
// The reference builds' name; 0x8377AB30 is registered as "character_move" / "Forward/Back".
extern int GA_CHARACTER_MOVE_FB;
// Burn's name; 0x8377AA8C is registered as "driving_accelerate" / "Accelerate". The right trigger fires on foot.
extern int GA_DRIVING_ACCELERATE;

#endif // INPUT_INPUTINITIALISATION_H
