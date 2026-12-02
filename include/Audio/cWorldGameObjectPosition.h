#ifndef AUDIO_CWORLDGAMEOBJECTPOSITION_H
#define AUDIO_CWORLDGAMEOBJECTPOSITION_H

#include "rws/attributes.h"
#include "rws/systemcommands.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/class.h"
#include "rws/attributes.h"
#include "cd2/memory.h"

namespace Audio
{
    class cWorldGameObject;
    // CD2's table (0x8215A508) has RWS::CAttributeHandler's eleven slots, then RetClass, IsA, RetClassName and Destruct in slots
    // 11 to 14, as Burn declares the class: a CAttributeHandler and RWS::CSystemCommands (RuffKing adds RWS::DynamicAllocationPolicy).
    class cWorldGameObjectPosition : public RWS::CAttributeHandler, public RWS::CSystemCommands
    {
    public:
        static __forceinline Fun_Runtime::cClass &StaticCreateClass()
        {
            // CD2 inlines the local-static guard and descriptor creation into the global initializer (0x83013AD8);
            // /Ob1 declines a plain inline function here, and CD2 keeps no separate copy.
            static Fun_Runtime::cClass *cWorldGameObjectPositionClass = new Fun_Runtime::cClass(0x677, "cWorldGameObjectPosition", 0x50);
            return *cWorldGameObjectPositionClass;
        }
        static const Fun_Runtime::cClass *ms_pcWorldGameObjectPositionClass;

        // CD2's factory initializes both vectors from this object's own g_GlobalConstants copy, then the created flag,
        // world-object pointer and ID. Each vector stores exactly x, y and z from the constructor and never the
        // homogeneous word, which is OldVec3's three-float constructor; Vec3(float, float, float) also stores w = 1.0
        // (cPickupBase::RetScriptPosition, 0x827090C8).
        __forceinline cWorldGameObjectPosition(const RWS::CAttributePacket &)
            : m_vPosition(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0, Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0,
                          Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
              m_vDirection(Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0, Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1,
                           Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0),
              m_bCreated(false), m_pWorldObject(0), m_nID(-1)
        {
        }
        virtual ~cWorldGameObjectPosition() {}
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &packet, bool);

        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        virtual const char *RetClassName() const;
        virtual void Destruct();
        // CD2: cWorldGameObjectPosition's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual void HandleAttributes(RWS::CAttributePacket const &); // 1: 0x82838028
    private:
        // Burn/RuffKing name the vector fields; CD2's factory stores confirm each offset. The 16-byte member
        // alignment keeps the vector offsets (0x20/0x30) and the 0x50 size that the reference Vec3 gave them.
        __declspec(align(16)) Fun_Runtime::OldVec3 m_vPosition;
        __declspec(align(16)) Fun_Runtime::OldVec3 m_vDirection;
        bool m_bCreated;
        cWorldGameObject *m_pWorldObject;
        int m_nID;
        CD2_LAYOUT_CHECKS(cWorldGameObjectPosition,
            CD2_SIZE(cWorldGameObjectPosition, 0x50)
            CD2_OFFSET(cWorldGameObjectPosition, m_vPosition, 0x20)
            CD2_OFFSET(cWorldGameObjectPosition, m_vDirection, 0x30)
            CD2_OFFSET(cWorldGameObjectPosition, m_bCreated, 0x40)
            CD2_OFFSET(cWorldGameObjectPosition, m_pWorldObject, 0x44)
            CD2_OFFSET(cWorldGameObjectPosition, m_nID, 0x48))
    };
}

#endif

