// Shared Load/Save-only interface, extracted unchanged from UI/cUIControl.h.
// RuffKing evidence and CD2 UI vtables have no virtual destructor here.
#ifndef SAVEGAME_CLOADSAVEOBJECT_H
#define SAVEGAME_CLOADSAVEOBJECT_H
namespace SaveGame
{
    class cLoadStream;
    class cSaveStream;
    class cLoadSaveObject
    {
    public:
        // RuffKing's interface vtable contains Load and Save only; no virtual destructor. Both are pure: CD2's own table
        // 0x820FF0CC, which the constructors of cUIControl (0x82897EC0), cWeatherSystem and cAgencyGarage store before
        // their own, holds _purecall (0x82F17DF0) in both slots.
        virtual void Load(cLoadStream *pStream) = 0;
        virtual void Save(cSaveStream *pStream) = 0;
    };
}
#endif
