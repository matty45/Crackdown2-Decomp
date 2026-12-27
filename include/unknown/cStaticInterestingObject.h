// unknown::cStaticInterestingObject: CD2 stand-in (in neither reference build). Constructor 0x82455940 calls
// cInterestingObject's (0x82453E98) out of line, then builds CAttributeHandler at +0x40 and CEventHandler at +0x58
// inline, stores its four tables (0x821022A8 primary, 0x821022CC registered class, 0x821022D4 attribute handler,
// 0x82102300 event handler), builds the identity matrix at +0x60 and the empty narrow string at +0xA0, and links
// iMsgScriptManagerBeginPlay. StaticCreateClass (0x824558A8) builds cClass(0x3EB, "cStaticInterestingObject", 0xC0);
// 0xC0 is the size its registrar gives.
// Primary table: cInterestingObject's seven slots (overrides: 0 destructor, 1 RetScriptTypeRegistration 0x824556F8,
// 3 RetScriptPosition 0x824557C8, 6 IsCharacterInRadius 0x82455F58), then RetClassName (7, 0x824557B8) and the shared
// Destruct body 0x8273FBA8 (8). The attribute handler's slot 1 is HandleAttributes (0x82455CC8), the event handler's
// slot 5 HandleEvents (0x82455E78); their slot-0 thunks (0x82456068, 0x82456060) adjust by 0x40 and 0x58.
// Member names are ours: the matrix is what the system command CMD_LoadMatrix sets (HandleAttributes); the string is
// the script file HandleEvents runs through cScriptHost::RunScriptFile when the script manager begins play.
#ifndef UNKNOWN_CSTATICINTERESTINGOBJECT_H
#define UNKNOWN_CSTATICINTERESTINGOBJECT_H

#include "rws/attributes.h"
#include "rws/eventhandler.h"
#include "fun_runtime/class.h"
#include "fun_runtime/mtx.h"
#include "fun_runtime/stringc.h"
#include "unknown/cInterestingObject.h"

namespace unknown
{
    class cStaticInterestingObject : public cInterestingObject, public RWS::CAttributeHandler, public RWS::CEventHandler
    {
    public:
        // The class's one attribute command (HandleAttributes, 0x82455CC8); the name is ours.
        enum
        {
            CMD_ScriptFile
        };
        // CD2 0x82455940: MakeNew (0x82455778) calls it out of line with only this.
        cStaticInterestingObject();
        // CD2 0x82455A98, called by the deleting destructor 0x82455A48.
        virtual ~cStaticInterestingObject();
        // CD2 0x824556F8: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // CD2 0x824557C8: the matrix's position row (still open).
        virtual Fun_Runtime::Vec3 RetScriptPosition() const;
        // CD2 0x82455F58.
        virtual bool IsCharacterInRadius(CHARACTER::cCharacter *pCharacter, float fRadiusSq);
        // CD2 0x82455708: registered-class virtual slot 0 reads this class descriptor.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x824557B8: returns the class name.
        virtual const char *RetClassName() const;
        // Slot 8: the shared body 0x8273FBA8 (the virtual destructor called with 0), as in the other classes that
        // follow RetClassName with Destruct.
        virtual void Destruct();
        virtual void HandleAttributes(const RWS::CAttributePacket &);
        virtual void HandleEvents(RWS::CMsg &);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static const Fun_Runtime::cClass *ms_pcStaticInterestingObjectClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // The script method "RetDirection" (CD2 0x824557F0, registered at 0x82455834): the matrix's at row.
        Fun_Runtime::OldVec3 RetDirection() const;
        // CD2 0x82455B90 (name ours): writes the object's ID (or 0) into the pedestrian nodes within m_fRange of its
        // position; called with true when the script manager begins play, with false by the destructor.
        void MarkNearbyPedestrianNodes(bool bMark);

    private:
        Fun_Runtime::Mtx m_Matrix;                // 0x60
        Fun_Runtime::cStringc m_strScriptFile;    // 0xA0

        CD2_LAYOUT_CHECKS(cStaticInterestingObject,
            CD2_SIZE(cStaticInterestingObject, 0xC0)
            CD2_OFFSET(cStaticInterestingObject, m_Matrix, 0x60)
            CD2_OFFSET(cStaticInterestingObject, m_strScriptFile, 0xA0))
    };
}

#endif // UNKNOWN_CSTATICINTERESTINGOBJECT_H
