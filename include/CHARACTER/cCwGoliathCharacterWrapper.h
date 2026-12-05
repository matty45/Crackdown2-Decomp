#include "gom/object_prototype.h"
#ifndef CHARACTER_cCwGoliathCharacterWrapper_H
#define CHARACTER_cCwGoliathCharacterWrapper_H

#include "rws/attributes.h"
#include "fun_runtime/class.h"
#include "CHARACTER/cCwCharacter.h"

namespace CHARACTER
{
    class cCwGoliathCharacterWrapper : public cCwCharacter
    {
    public:
        // CD2 spawning initializer 0x82FAD370 names placement factory 0x82542228.
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *);
        // CD2 0x82542318: the placement factory (0x82542228) calls it out of line with the prototype.
        cCwGoliathCharacterWrapper(GOM::cObjectPrototype *);
        static const Fun_Runtime::cClass *ms_pcCwGoliathCharacterWrapperClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x82542128 / 0x82542138: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x82542268: primary slot 62; RuffKing's override name, the role test as its body has.
        virtual bool IsManagedByActivityManager();
        // CD2 0x82542248: primary slot 347 (CanUpdate; RuffKing's name). CD2 folds it with slots 348/349,
        // CanUpdateAnimation/CanUpdatePhysics, so all three have this body in the reference.
        virtual bool CanUpdate();

        // RuffKing's nested prototype, base CHARACTER::cCwCharacter::cCwCharacterPrototype. CD2's MakeNew
        // (0x82542198) allocates 0x340 bytes, calls the base prototype's constructor and installs table 0x82005618.
        class cCwGoliathCharacterWrapperPrototype : public cCwCharacter::cCwCharacterPrototype
        {
        public:
            // CD2 table 0x82005618 slot 1 (0x82542EB8); forwards to the cCwCharacterPrototype implementation.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            // CD2 table 0x82005618 slot 5 (0x82542EC0): Ret_OK, as cObjectPrototype's Init.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            CD2_LAYOUT_CHECKS(cCwGoliathCharacterWrapperPrototype,
                CD2_SIZE(cCwGoliathCharacterWrapperPrototype, 0x340))
        };
    };
}

#endif
