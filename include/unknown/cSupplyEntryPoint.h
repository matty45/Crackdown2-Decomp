#include "gom/game_base.h"
#include "gom/object_prototype.h"
#include "rws/attributes.h"
// unknown::cSupplyEntryPoint (Crackdown 2): STAND-IN with only its runtime class descriptor; its bases are not modelled yet.
// StaticCreateClass (0x8273FC98) builds cClass(0x101F, "cSupplyEntryPoint", 0x140); 0x140 is the size its registrar gives.
#ifndef UNKNOWN_CSUPPLYENTRYPOINT_H
#define UNKNOWN_CSUPPLYENTRYPOINT_H

#include "fun_runtime/class.h"

namespace unknown
{
    class cSupplyEntryPoint : public cGameBase
    {
    public:
        // Prototype name ours, from cSupplyEntryPoint::MakeNew (0x8273FB08).
        // CD2 confirms the shared parent constructor and Init slot 5 (0x82740858).
        // Interface only: this does not describe instance fields or allocation size.
        class cSupplyEntryPointPrototype : public cGameBase::cGameBasePrototype
        {
        public:
            // CD2's MakeNew (0x8273FB08) inlines this construction: cGameBasePrototype's out-of-line constructor
            // (0x82652850), then its own vptr, the shared client vptr and the four fields below. Names are ours.
            __forceinline cSupplyEntryPointPrototype(const RWS::CAttributePacket &packet)
                : cGameBasePrototype(packet), m_bE0(false), m_bPrototypeStateFlag(false), m_bE2(true), m_nE4(-1) {}

            // CD2 0x82740710: table 0x82142248 slot 1, installed by MakeNew (0x8273FB48). Calls the base handler
            // and reads this class's attribute packet.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            // Names of the fields at 0xE0/0xE2/0xE4 are ours; HandleAttributes sets each from a command id.
            unsigned char m_bE0; // 0xE0: command 0, rwSwap32(value) != 0
            unsigned char m_bPrototypeStateFlag; // 0xE1: command 1; slot 145 getter reads it
            char m_bE2; // 0xE2: command 3, first byte of the value minus one; signedness is ours
            int m_nE4;           // 0xE4: command 2, VFX::cParticleEffectManager::RetEffectId of the name

            CD2_LAYOUT_CHECKS(cSupplyEntryPointPrototype,
                CD2_SIZE(cSupplyEntryPointPrototype, 0xF0)
                CD2_OFFSET(cSupplyEntryPointPrototype, m_bE0, 0xE0)
                CD2_OFFSET(cSupplyEntryPointPrototype, m_bPrototypeStateFlag, 0xE1)
                CD2_OFFSET(cSupplyEntryPointPrototype, m_bE2, 0xE2)
                CD2_OFFSET(cSupplyEntryPointPrototype, m_nE4, 0xE4))
        };

        // CD2 0x8273FA98: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x8273FB98: primary virtual slot 11 returns the registered class name.
        virtual const char *RetClassName() const;
        // CD2 0x827405F8, 0x82740530 and 0x8273FEE8: this class's own primary slots 141..143.
        virtual void vf141();
        virtual void vf142();
        virtual void vf143();
        // CD2 0x8273FFF8 (slot 144) clears the byte at 0x138; 0x8273FC88 (slot 145) reads the prototype's 0xE1.
        // Descriptions ours: CD2 registers no script name for either.
        virtual void ClearStateFlag();
        virtual unsigned char RetPrototypeStateFlag() const;
        // CD2 spawning initializer 0x82FF9598 names placement factory 0x8273fbc0.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcSupplyEntryPointClass;
        static Fun_Runtime::cClass &StaticCreateClass();
    private:
        // Unmodelled instance fields between the cGameBase end and the byte the slot-144 function clears.
        unsigned char m_unknown120[0x138 - 0x120];
        unsigned char m_bStateFlag; // 0x138

        CD2_LAYOUT_CHECKS(cSupplyEntryPoint,
            CD2_SIZE(cSupplyEntryPoint, 0x140)
            CD2_OFFSET(cSupplyEntryPoint, m_bStateFlag, 0x138))
    };
}

#endif // UNKNOWN_CSUPPLYENTRYPOINT_H

