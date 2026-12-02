// CHARACTER::cRagDoll (Crackdown 2): STAND-IN, member prefix only. RuffKing's PDB supplies the member order; CD2's
// cCharacterMotion accessors (0x825512C0, 0x82551910, 0x82551960, 0x82551A08, 0x82551A60) read the ragdoll pointer at
// 0x810 (RuffKing's m_pRagdoll at 0x830, shifted 0x20 by the smaller CD2 cCharacterMotion) and its flags at
// +0x524/+0x525/+0x527, which agree with RuffKing's m_bUsingRagdoll/m_bUsingBlending/m_bCarry. Storage after +0x527 is
// not asserted; this header exists only so those flags are reached through a typed member.
#ifndef CHARACTER_CRAGDOLL_H
#define CHARACTER_CRAGDOLL_H

#include "cd2/layout.h"
#include "fun_runtime/mtx.h"
#include "Havok/hkArray.h"
#include "Havok/hkQuaternion.h"
#include "Havok/hkVector4.h"

class hkPhysicsSystem;
class hkRagdollInstance;
class hkRagdollRigidBodyController;
class hkSkeleton;
namespace Anim { class cCharacterAnimSet; }

namespace CHARACTER
{
    class cCharacter;
    class cRagdollProfile;
    class cRagDoll;

    class cRagdollPhyIF
    {
    private:
        cRagDoll *m_pRagDoll; // 0x0
    };

    class cBodyDamage
    {
    public:
        bool abLimp[13];      // 0x0
        bool bLimpLeftArm;    // 0xD
        bool bLimpRightArm;   // 0xE
        bool bLimpLeftLeg;    // 0xF
        bool bLimpRightLeg;   // 0x10
        bool bBodyLimp;       // 0x11
    };

    class cBone
    {
    public:
        hkVector4 m_position;   // 0x0
        hkQuaternion m_rotation; // 0x10
    };

    class cRagDoll
    {
    public:
        cRagdollPhyIF m_PhyIF;                           // 0x0
        cRagdollProfile *m_pProfile;                     // 0x4
        Anim::cCharacterAnimSet *m_pAnim;                // 0x8
        cCharacter *m_pCharacter;                        // 0xC
        unsigned int m_nLastMovementFrame;               // 0x10
        hkRagdollRigidBodyController *m_pBoneController; // 0x14
        hkRagdollInstance *m_ragdollInstance;            // 0x18
        hkPhysicsSystem *m_pRagdollSystem;               // 0x1C
        Fun_Runtime::Mtx m_aParentDiffs[13];             // 0x20
        cBone m_BoneStart[13];                           // 0x360
        hkArray<cBone> m_aOffsets;                       // 0x500
        hkSkeleton *m_pRagdollSkeleton;                  // 0x50C
        cBodyDamage m_Damage;                            // 0x510
        bool m_initFeedback;                             // 0x522
        bool m_bTestMode;                                // 0x523
        bool m_bUsingRagdoll;                            // 0x524
        bool m_bUsingBlending;                           // 0x525
        bool m_bStatic;                                  // 0x526
        bool m_bCarry;                                   // 0x527

        CD2_LAYOUT_CHECKS(cRagDoll,
            CD2_OFFSET(cRagDoll, m_aParentDiffs, 0x20)
            CD2_OFFSET(cRagDoll, m_BoneStart, 0x360)
            CD2_OFFSET(cRagDoll, m_aOffsets, 0x500)
            CD2_OFFSET(cRagDoll, m_pRagdollSkeleton, 0x50C)
            CD2_OFFSET(cRagDoll, m_Damage, 0x510)
            CD2_OFFSET(cRagDoll, m_bUsingRagdoll, 0x524)
            CD2_OFFSET(cRagDoll, m_bUsingBlending, 0x525)
            CD2_OFFSET(cRagDoll, m_bCarry, 0x527))
    };
}

#endif // CHARACTER_CRAGDOLL_H
