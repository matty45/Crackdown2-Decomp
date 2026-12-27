#include "fun_runtime/class.h"
#include "gom/object_prototype.h"
// Prop::cTrafficLight (CD2 layout, 0xE60 bytes) and its prototype (0x510 bytes). Evidence:
// - Sizes: the registrar (0x82FFC358) registers cTrafficLight with size 0xE60; the prototype's MakeNew (0x827473C0)
//   allocates 0x510 bytes and calls cPropPrototype's constructor (0x8272D390), then zeroes 0x4F0 and sets the byte at
//   0x500 to 0xFF.
// - Fields (RuffKing names, CD2 offsets; RuffKing's are 0x70 higher, its cProp being 0xEA0 bytes): the constructor
//   (0x82747470) stores a doubleword at 0xE30 (m_iTrafficControlEdgeID), words at 0xE38 and 0xE3C (the colours) and
//   bytes at 0xE40-0xE42. UpdateRenderMatrix (0x827478F8) compares the two colours as signed words (an enum), tests the
//   three bytes and copies 0xE3C to 0xE38. The words from 0xE44 are one light per light index (AddLight reads 0xE44 +
//   index times 4). The constructor and destructor link m_pNextActive/m_pPrevActive at 0xE4C/0xE50;
//   these are RuffKing's member names, with CD2 offsets.
// - The prototype's word at 0x4F0 is the number of lights: unsigned (cmplw against the loop index), read through
//   m_pPrototype (0x44). AddLight picks one of the words at 0x4F4, 0x4F8 and 0x4FC by colour. MakeNew sets byte 0x500
//   to -1. RuffKing names this byte m_nTrafficLightType; CD2 HandleAttributes (0x82747C80, command 1) fills it
//   with the configured light name's VFX light-definition index (lookup 0x827FBF30 returns -1 if not found).
// - Primary vtable 0x8200F530: UpdateRenderMatrix is slot 26 (see Prop/cProp.h). Only the functions matched so far are
//   declared.
// - The colours are AI::cJunctionNodeController::eSignalColour (AI/cJunctionNodeController.h).
#ifndef PROP_CTRAFFICLIGHT_H
#define PROP_CTRAFFICLIGHT_H

#include "cd2/layout.h"
#include "Prop/cProp.h"
#include "AI/cJunctionNodeController.h"

namespace VFX { class cGlobalLight; }

namespace Prop
{
    class cTrafficLight : public cProp
    {
    public:
        // CD2 table 0x8200F530 has 343 primary slots. Names/signatures of these slots remain unrecovered.
        virtual void vf341(); // primary slot 341
        virtual void vf342(); // primary slot 342

        // CD2 descriptor 0x8237e118 names this class; spawning registration 0x82FFC3A8.
        static Fun_Runtime::cClass &StaticCreateClass();

        // RuffKing names; CD2 RetClass/IsA read the descriptor at 0x8384C1BC.
        static const Fun_Runtime::cClass *ms_pcTrafficLightClass;
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // RuffKing signature and CD2 placement factory 0x82747450.
        cTrafficLight(GOM::cObjectPrototype *prototype);
        virtual ~cTrafficLight();
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory);

        class cTrafficLightPrototype : public cProp::cPropPrototype
        {
        public:
            cTrafficLightPrototype(const RWS::CAttributePacket &packet) : cPropPrototype(packet) {}
            // CD2 prototype vtable slot 5 (0x82747C70) returns the file's Ret_OK.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            unsigned int m_nNumLights;               // 0x4F0
        private:
            unsigned int m_unk4F4[3];
        public:
            signed char m_nTrafficLightType; // 0x500: VFX light-definition index; -1 means unset or not found
        private:
            unsigned char m_pad501[0x510 - 0x501];

        public:
            // CD2: cTrafficLightPrototype's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
            // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
        public:
            virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x82747C80
        public:
            CD2_LAYOUT_CHECKS(cTrafficLightPrototype,
                CD2_SIZE(cTrafficLightPrototype, 0x510)
            CD2_OFFSET(cTrafficLightPrototype, m_nNumLights, 0x4F0)
            CD2_OFFSET(cTrafficLightPrototype, m_nTrafficLightType, 0x500))
        };

    protected:
        long long m_iTrafficControlEdgeID;                               // 0xE30
        AI::cJunctionNodeController::eSignalColour m_eCurrentColour;     // 0xE38
        AI::cJunctionNodeController::eSignalColour m_eNewColour;         // 0xE3C
        bool m_bLightActive;                                             // 0xE40
        bool m_bFirstRender;                                             // 0xE41
        bool m_bIsBroken;                                                // 0xE42
    private:
        VFX::cGlobalLight *m_paBillboardLight[2];                         // 0xE44
        cTrafficLight *m_pNextActive;                                   // 0xE4C
        cTrafficLight *m_pPrevActive;                                   // 0xE50
        unsigned char m_padE54[0xE60 - 0xE54];
        static cTrafficLight *ms_pFirstActive;                          // CD2 0x83800FA8

    public:
        virtual const char *RetClassName() const;
        virtual bool EnterRenderableState(eResourcesType eResources);                           // slot 31, 0x82747898
        virtual void UpdateRenderMatrix();                               // slot 26, 0x827478F8

        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);

    protected:
        bool AddLight(int, AI::cJunctionNodeController::eSignalColour);  // 0x82747998

        // CD2: cTrafficLight's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x82747740
        virtual bool EnterPhysicalState(); // 7: 0x8272A070
        virtual void TickUpdate(float fDeltaTime); // 23: 0x822C2DF0
        virtual void LeaveRenderableState(); // 32: 0x827478A8
        // RuffKing's; LeaveRenderableState calls CD2 0x82747B90 first.
        void RemoveAllLights();
        virtual void TurnOffLights(); // 326: 0x82747C28
        virtual void vf338(); // 338: 0x82747C20
    protected:
        // CD2: cTrafficLight's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void LeaveGhostState(); // 272: 0x82686318
    protected:
        CD2_LAYOUT_CHECKS(cTrafficLight,
            CD2_SIZE(cTrafficLight, 0xE60)
            CD2_OFFSET(cTrafficLight, m_iTrafficControlEdgeID, 0xE30)
            CD2_OFFSET(cTrafficLight, m_eCurrentColour, 0xE38)
            CD2_OFFSET(cTrafficLight, m_eNewColour, 0xE3C)
            CD2_OFFSET(cTrafficLight, m_bLightActive, 0xE40)
            CD2_OFFSET(cTrafficLight, m_bFirstRender, 0xE41)
            CD2_OFFSET(cTrafficLight, m_bIsBroken, 0xE42)
            CD2_OFFSET(cTrafficLight, m_paBillboardLight, 0xE44)
            CD2_OFFSET(cTrafficLight, m_pNextActive, 0xE4C)
            CD2_OFFSET(cTrafficLight, m_pPrevActive, 0xE50))

    public:
        // CD2 table 0x8200F530 differs from cProp at these inherited slots.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *); // slot 18: 0x827476C8
    };
}

#endif // PROP_CTRAFFICLIGHT_H


