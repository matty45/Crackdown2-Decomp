// STAND-IN: RuffKing names/layout; CD2 seven-slot interface +0x7AC has a virtual destructor.
#ifndef CD2_EQUIP_CSATCHELCHARGETARGET_H
#define CD2_EQUIP_CSATCHELCHARGETARGET_H
#include "fun_runtime/mtx.h"
#include "fun_runtime/vec3.h"
class cGameBase;
namespace Equip
{
    class cCWSatchelCharge;
    class cSatchelChargeTarget
    {
    private:
        cCWSatchelCharge *m_pFirstSatchel;
    public:
        // RuffKing's destructor is out of line; CD2's vehicle and prop destructors (0x826CE0E8, 0x82729538) inline it:
        // the table store, then DetachAllSatchelCharges (0x82621968, RuffKing's name).
        virtual ~cSatchelChargeTarget() { DetachAllSatchelCharges(); }
        void DetachAllSatchelCharges();
        // Ours: cSucknBlowGun::SetTarget (0x82636588) tests the list before it detaches the charges.
        bool HasSatchelCharges() const { return m_pFirstSatchel != 0; }
        // RuffKing's name; CD2 0x826218A8 unlinks the charge and notifies it (slot 435) and the target (slot 6).
        void DetachSatchelCharge(cCWSatchelCharge *pSatchel);
        // RuffKing's (out of line there, 0x826FAF58). CD2 has no copy: cVehicle's UpdateRenderMatrix (0x826DA5B8) and
        // 0x82233248 expand it. Defined in Equip/cCWSatchelCharge.h, which has the charge's list link.
        inline void UpdateAttachedSatchelCharges();
        virtual bool CanHaveAttachedSatchelCharge(const Fun_Runtime::Vec3 &) const;
        virtual cGameBase *RetSatchelAttachObject();
        virtual Fun_Runtime::Mtx RetSCTransform(int);
        virtual int RetSCBone(Fun_Runtime::Vec3);
    protected:
        virtual void OnAttachSatchelCharge(cCWSatchelCharge *);
        virtual void OnDetachSatchelCharge(cCWSatchelCharge *);
        CD2_LAYOUT_CHECKS(cSatchelChargeTarget, CD2_SIZE(cSatchelChargeTarget, 8)
            CD2_OFFSET(cSatchelChargeTarget, m_pFirstSatchel, 4))
    };
}
#endif
