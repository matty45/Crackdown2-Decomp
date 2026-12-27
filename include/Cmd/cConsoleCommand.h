// Cmd::cConsoleCommand (Crackdown 2): STAND-IN, 0x20 bytes. RuffKing's CommandProcessor/cConsoleCommand.h names the
// class; the layout is from CD2's code (cRopes' member at 0xAC, cProjectedDecal's nine members at 0x16C, 0x20 apart,
// whose constructors CD2 inlines and whose destructor 0x825D0D50 it calls). Moved here unchanged from VFX/cRopes.h so
// that every owner includes one definition.
#ifndef CMD_CCONSOLECOMMAND_H
#define CMD_CCONSOLECOMMAND_H

#include "cd2/layout.h"

namespace Cmd
{
    class cConsoleCommand
    {
    public:
        cConsoleCommand()
        {
            m_a = 0; m_d = 0; m_e = 0; m_b = 0; m_c = 0; m_f = 0; m_i = false; m_g = 0;
        }
        ~cConsoleCommand();
        void Add(const wchar_t *name, void (*fn)(void *, wchar_t *), void *obj, const wchar_t *blank,
                 const wchar_t *category, bool b, void *extra);
    private:
        unsigned int m_a, m_b, m_c, m_d, m_e, m_f, m_g;
        bool m_h;
        bool m_i;
        char m_pad[2];

        CD2_LAYOUT_CHECKS(cConsoleCommand,
            CD2_SIZE(cConsoleCommand, 0x20))
    };
}

#endif // CMD_CCONSOLECOMMAND_H
