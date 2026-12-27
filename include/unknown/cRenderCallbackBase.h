// STAND-IN, names ours: the base of cNoiseVolumesManager. Its table (0x8214D42C) has two slots: a deleting destructor
// (0x827992A0) that only restores the table, so the destructor is inline and empty, and an empty virtual
// (0x82580578). The manager's table (0x8214D62C) overrides slot 1 with its per-frame render (0x8279D118), which the
// renderer (0x825D3EE0) calls on RetNoiseVolumesManager() with its own first argument, whose type is not recovered.
// The manager's destructor (0x8279ABB8) ends by storing this table. Kynapse reader classes store the same table:
// identical tables are folded, so it names no class of its own.
#ifndef unknown_cRenderCallbackBase_H
#define unknown_cRenderCallbackBase_H

namespace unknown
{
    class cRenderCallbackBase
    {
    public:
        virtual ~cRenderCallbackBase() {}
        virtual void Render(void *pView) {}
    };
}

#endif
