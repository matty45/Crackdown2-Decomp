// The renegades mode's debug display switch: STAND-IN, the header's name and the variable's are ours, after the console
// command L"togglerenegadesdebug" whose function (CD2 0x828416A0) flips it. Its only other reader is CD2 0x82873A40, in
// the game-mode code before cRenegadesGameModePrototype.
#ifndef GAMEMANAGEMENT_RENEGADESDEBUG_H
#define GAMEMANAGEMENT_RENEGADESDEBUG_H

namespace GameManagement
{
    extern bool g_bRenegadesDebug; // CD2 0x8380162A
}

#endif // GAMEMANAGEMENT_RENEGADESDEBUG_H
