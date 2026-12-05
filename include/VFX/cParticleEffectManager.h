#include "fun_runtime/class.h"
#include "cd2/layout.h"
#include "rws/attributes.h"
// VFX::cParticleEffectManager (Crackdown 2): STAND-IN for the class name only. Base cNonGameBase, as in RuffKing's
// header; RetClassName (0x827DEDF8) is slot 11 of the vtable at 0x820098B8, as cNonGameBase's RetClassName.
#ifndef VFX_CPARTICLEEFFECTMANAGER_H
#define VFX_CPARTICLEEFFECTMANAGER_H

#include "gom/non_game_base.h"

namespace VFX
{
    class cParticleEffectInstance;

    class cParticleEffectManager : public cNonGameBase
    {
    public:
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcParticleEffectManagerClass;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x827DED40 / 0x827DED50: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        int RetEffectId(const char *); // RuffKing name; CD2 0x827EB880
        // RuffKing name. CD2 0x827EB918 marks the instance terminated and updates the manager's counters; the owners'
        // release sequences call it between SetAsOrphan and Release. CD2's body returns its `this` in r3, and the
        // chopper's effect loops keep the manager there across the call, so the return is modelled as this pointer.
        cParticleEffectManager *TerminateParticleEffect(cParticleEffectInstance *instance);
        // RuffKing names this resource operation. CD2 0x827EA810 takes only the
        // resource name and obtains its manager from the singleton internally.
        static void UnregisterParticleEffectResource(const char *);
    public:
        // Out of line: CD2 0x82358538 (MakeNew calls it).
        cParticleEffectManager();

    private:
        unsigned char m_unmodelled7C[0x370 - 0x7C];

        CD2_LAYOUT_CHECKS(cParticleEffectManager, CD2_SIZE(cParticleEffectManager, 0x370))

    };
    extern cParticleEffectManager *g_pParticleEffectManager;
}

#endif // VFX_CPARTICLEEFFECTMANAGER_H
