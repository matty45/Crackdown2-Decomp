// Fun_Runtime::Mtx: STAND-IN for the 0x40-byte, 16-byte-aligned matrix. RuffKing's wraps an XMMATRIX (its inline
// constructor builds the identity with vector code); CD2's is older: four OldVec3 rows, each built by OldVec3's
// three-float constructor in the matrix constructor's member-initializer list. That leaves each row's fourth word
// untouched, and the inlined constructor keeps the matrix's address in a register it never reads (the `addi rX,
// this, 0x20` of cBasePatrolRouteEvent's constructor 0x824BFA80 and cNetGameSpawnPoint's 0x8284D908), which body
// assignments of the same values do not. Row names are ours, after RuffKing's GetRight/GetUp/GetAt/GetPos.
#ifndef FUN_RUNTIME_MTX_H
#define FUN_RUNTIME_MTX_H

#include "cd2/layout.h"
#include <ppcintrinsics.h>
#include "fun_runtime/oldvec3.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/vec4.h"

namespace Fun_Runtime
{
    __declspec(align(16)) class Mtx
    {
    public:
        OldVec3 m_Right;
        OldVec3 m_Up;
        OldVec3 m_At;
        OldVec3 m_Pos;

        Mtx() : m_Right(1.0f, 0.0f, 0.0f), m_Up(0.0f, 1.0f, 0.0f), m_At(0.0f, 0.0f, 1.0f), m_Pos(0.0f, 0.0f, 0.0f) {}

        // RuffKing/Burn declare it inline; CD2 has one out-of-line copy, 0x823CDD98, called from 368 sites
        // (cPickupBase::SetPosition, 0x8270A460, copies a particle effect's matrix with it).
        Mtx(const Mtx &In);

        // RuffKing's name. CD2 returns the row by value as a Vec4 (all four words): cBody::IsUpsideDown (0x82684338)
        // computes the row's address, copies the row to a stack slot with two doubleword loads and stores and reads y
        // there, which is the implicit copy of the 16-byte-aligned Vec4 (fun_runtime/vec4.h).
        Vec4 GetUp() const { return *(const Vec4 *)&m_Up; }

        // RuffKing's name: CD2's cPickupBase::SetPosition (0x8270A460) stores the position's three floats into the
        // position row, its fourth word untouched.
        void SetPos(Vec3 pos)
        {
            m_Pos.x = pos.x;
            m_Pos.y = pos.y;
            m_Pos.z = pos.z;
        }

        // RuffKing/Burn name (their out-of-line body 0x8272D2B8): rotates the translation by the
        // matrix's basis and adds it to this matrix's position row.
        Mtx &TranslatePre(Vec3 const &translation);

        // CD2 0x8284D870 copies all four rows as vectors, fourth words included.
        Mtx &operator=(const Mtx &other)
        {
            __stvx(__lvx(&other.m_Right, 0), &m_Right, 0);
            __stvx(__lvx(&other.m_Up, 0), &m_Up, 0);
            __stvx(__lvx(&other.m_At, 0), &m_At, 0);
            __stvx(__lvx(&other.m_Pos, 0), &m_Pos, 0);
            return *this;
        }

        CD2_LAYOUT_CHECKS(Mtx,
            CD2_SIZE(Mtx, 0x40)
            CD2_OFFSET(Mtx, m_Right, 0x0)
            CD2_OFFSET(Mtx, m_Up, 0x10)
            CD2_OFFSET(Mtx, m_At, 0x20)
            CD2_OFFSET(Mtx, m_Pos, 0x30))
    };
}

#endif
